#include "overlay.h"

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "camera.h"
#include "cardplay_run.h"
#include "eyefx.h"
#include "flasheyes.h"
#include "hudgrab.h"
#include "gputime.h"
#include "gripicon_run.h"
#include "hudmarks.h"
#include "hudplacerun.h"
#include "nametags.h"
#include "jethuddraw.h"
#include "lensfitrun.h"
#include "lensround.h"
#include "log.h"
#include "menustate.h"
#include "podhalf.h"
#include "scenebagrun.h"
#include "scopeview.h"
#include "shaders.h"
#include "togetherpolicy.h"
#include "views.h"
#include "vrmenu.h"

namespace {

// ---- Each eye's own passes, the HUD's depth (2026-11-25: build\designs\per_eye_effects.md) ----
// weapon.txt "dofroute 0": the depth of field's two composites (eyefx.h) routed by their viewport alone, as before 2026-11-25. On: by what they are, each
// view's own drawn over its own eye only, whatever viewport it comes with (the suppression blur's clear middle came with the window's, which was routed
// right already; the depth of field by distance had never been seen: with an eye's viewport the left eye would have had the right eye's blurred picture).
std::atomic<bool> g_dofRoute{true};
std::atomic<float> g_blurShare{1.0f};   // how much of the suppression blur is drawn now (SetSuppressionBlur, #126)
std::atomic<float> g_serverBlur{0.0f};  // the server's share of it (SetServerBlur)
std::atomic<bool> g_blurOn{true}, g_blurByServer{false};  // the player's switch, and whether the server's share counts
// "fxcensus 0": no screen effects' census. On: once a second at most, a line when an effect drawn by the first view found no match after the second's
// picture, when something after it read an eye's picture with an eye's viewport, and what was held (nothing changes by it).
std::atomic<bool> g_census{true};
// "fxreaders 1": an effect on the window with an eye's viewport that reads its view's own picture taken as that view's own pass (the first view's drawn
// into the left eye, the second's into the right half only), as the depth of field is. Off (the default till a film shows one): as before.
std::atomic<bool> g_readers{false};
// "fxhold 1": an effect the first view draws with no match after the second's picture three frames running (the census's "alone") drawn into the left eye
// as the game draws it and again into the right half just after the right eye's picture: the right eye gets it too. Off (the default): skipped, as before.
std::atomic<bool> g_hold{false};
// "huddepth 2": the HUD on a flat plane 2 m ahead (each eye's copy moved toward the other by half the disparity: eyefx.h); 0 (the default): at infinity,
// the same pixels in both eyes, as before. Which depth is the owner's to choose (1.5, 2, 3 m side by side): at infinity the HUD doubles over the gun in the
// hands, at 2 m over what's far (and the world markers with it, till each gets its own depth), so nothing is moved until he has.
std::atomic<float> g_hudDepth{0.0f};
// "hudscale 0.8": the HUD drawn that size about each eye's middle (the owner's call); 1: as the game lays it out.
std::atomic<float> g_hudScale{1.0f};
std::atomic<bool> g_hudSeat{true};
// "hudeye 1": the HUD and the game's menus whole in each eye's own square, whatever viewport their draws come with. The HUD sets none that reaches the card (it
// asks for the window's, and the game, which thinks that is what's set, drops the call), so it comes out with the last one set before it: an eye's while a
// damage effect's pass runs, the window's otherwise (the second eye's picture's). Then its one layout lies over both eyes: its left half in the left eye, its
// right half in the right, and what is straight ahead on the seam between them (measured 2026-12-16: the ammo in the right eye alone, an objective's marker
// over an empty wall, prompts cut at the middle, the whole HUD jumping from one layout to the other as the soldier is hurt). Some places leave an eye's all
// the time, nobody hurt: the gas mask on the face (40 minutes on end of Comrades, its log of 2026-12-16), drops on the lens (the pause menu stands in each
// eye's square, as with the word, in all 20 pictures kept of it in Uprising) and Guillotine's opening (5 more; over the window in 6 from later there,
// 2026-12-02). 1 is the default since 2026-12-22 (the owner has played with it since 2026-12-16; without it the pause menu's left half is in the left eye and
// its right half in the right); 0: wherever the viewport it comes with puts it, as before.
// The menus are the pause menu and, once a mission has put the VR view on, the main menu (HudTime). Their mouse isn't moved with them: the game looks for the
// row under the pointer where its own layout over the whole window has that row (window.cpp hands it the mouse so), not where it's drawn now. The arrow keys
// move the highlight, and Enter or the right stick's click picks the row that's lit, as ever; README.md says so beside the word.
std::atomic<int> g_hudEye{1};
// (The campaign's: together mode's HUD is laid out as this fork has it, the wrist map's grab and the vehicles' place reckoned from that: docs/UPSTREAM-SYNC.md.)
int HudEye() { return togetherpolicy::Current() == togetherpolicy::Mode::kTogether ? 0 : g_hudEye.load(std::memory_order_relaxed); }
// A re-issued held effect passes through the hooks untouched.
thread_local bool t_reissuing = false;

// ---- The enemies' orange markers, taken off ----
// BF3's HUD marks enemies with orange diamonds (squadmates and objectives blue); in VR they're drawn
// at the screen's distance, not the enemy's, and the user wants them gone (2026-10-31: they were the
// "crosshairs"). Their draws can't be told from the blue ones (the same icon sheet and shaders, the
// colour put on inside the game's own shader), so the window's picture is copied just before the
// HUD is drawn, and at Present, wherever the HUD made a pixel more orange, it goes back to what it
// was. Blue markers, white text and red damage marks are left. weapon.txt "orangemarkers 1": keep
// them.
std::atomic<bool> g_keepOrange{false};
std::atomic<bool> g_keepCrosshair{false};  // weapon.txt "crosshair 1": the game's crosshair left on (Draw)
std::atomic<bool> g_keepDamageArcs{false};  // weapon.txt "huddamage 1": the game's red arcs where a hit came from left on (Draw, hudmarks.h)
std::atomic<bool> g_keepHitMarkers{false};  // weapon.txt "hitmarkers 1": the game's hit indicator left on (Draw, hudmarks.h)

// Two passes: where the HUD made a pixel more orange (a mask, its mips made by the hardware), then
// everything the HUD drew near that put back as it was: the markers' white rim and dark shadow
// aren't orange themselves and stayed as a ghost ring when only the orange was taken off.
constexpr char kKeyShader[] = R"(
Texture2D<float4> before : register(t0);
Texture2D<float4> after : register(t1);
Texture2D<float> mask : register(t2);
SamplerState linearClamp : register(s0);
void VS(uint id : SV_VertexID, out float4 pos : SV_Position, out float2 uv : TEXCOORD0) {
    uv = float2((id << 1) & 2, id & 2);
    pos = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1);
}
// How orange a colour is: green between red and blue, as far from both as it can be.
float Orange(float3 c) { return min(c.r - c.g, c.g - c.b); }
float Mark(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    int3 p = int3(pos.xy, 0);
    float4 b = before.Load(p), a = after.Load(p);
    // The HUD's own pixel orange too: a white or grey icon over the teal scene is "more orange" than the scene
    // and was cut out as a square (the blur study, 2026-10-31).
    return Orange(a.rgb) > 0.05 && Orange(a.rgb) - Orange(b.rgb) > 0.06 && a.r > b.r + 0.03 ? 1 : 0;
}
float4 PutBack(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    int3 p = int3(pos.xy, 0);
    // A 32-pixel mip, sampled between texels: any orange within about 40 pixels.
    return mask.SampleLevel(linearClamp, uv, 5) > 0.0005 ? before.Load(p) : after.Load(p);
}
// What PutBack takes off laid again for each eye where the game's camera saw it (jethuddraw.h TakeLayer): the HUD's own part of a pixel is told from the
// scene under it by the two pictures (the least cover that can have made the one of the other), and goes over what is there now. Read from the left eye's
// copy of the layer, four times a pixel (the layer is laid out twice as wide as an eye's square: its lines are half as thick across as they are high).
cbuffer Lay : register(b0) {
    float4 toLayer[6];  // each eye's three rows: a point of its picture (x, y, 1) to the layer's (x z, y z, z)
    float4 place;       // an eye's pixels, the HUD's scale, its share to the right in the left eye, and its share down
};
float2 InLayer(float2 at, int eye) {  // the layer's point under a pixel, as the left eye's copy has it (uv of the window); off it: -1
    float3 p = float3((at.x - eye * place.x) / place.x * 2 - 1, 1 - at.y / place.x * 2, 1);
    float3 l = float3(dot(toLayer[eye * 3].xyz, p), dot(toLayer[eye * 3 + 1].xyz, p), dot(toLayer[eye * 3 + 2].xyz, p));
    float2 q = l.xy / max(l.z, 1e-4);
    float2 there = float2((0.5 + 0.5 * q.x * place.y) * place.x + place.z, (0.5 - 0.5 * q.y * place.y) * place.x + place.w);
    bool on = l.z > 1e-4 && abs(q.x) <= 1 && abs(q.y) <= 1 && there.x >= 0.5 && there.x <= place.x - 0.5 && there.y >= 0.5 && there.y <= place.x - 0.5;
    return on ? there / float2(2 * place.x, place.x) : float2(-1, -1);
}
float4 LayAgain(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    int eye = pos.x >= place.x ? 1 : 0;
    float2 middle = InLayer(pos.xy, eye);
    if (middle.x < 0 || mask.SampleLevel(linearClamp, middle, 5) <= 0.0005)
        discard;
    float4 sum = 0;
    [unroll] for (int i = 0; i < 4; ++i) {
        float2 at = InLayer(pos.xy + float2((i & 1) * 0.5 - 0.25, (i >> 1) * 0.5 - 0.25), eye);
        float3 a = after.SampleLevel(linearClamp, at, 0).rgb, b = before.SampleLevel(linearClamp, at, 0).rgb, d = a - b;
        float3 cover = d > 0 ? d / max(1 - b, 1e-3) : -d / max(b, 1e-3);
        float c = at.x < 0 ? 0 : saturate(max(cover.r, max(cover.g, cover.b)));
        sum += float4(max(d + c * b, 0) * (c > 0), c);
    }
    return sum / 4;
}
)";

struct KeyResources {
    ID3D11Texture2D* before = nullptr;
    ID3D11Texture2D* after = nullptr;
    ID3D11Texture2D* mask = nullptr;            // where the HUD put orange, with mips
    ID3D11ShaderResourceView* views[3] = {};    // before, after, mask
    ID3D11RenderTargetView* maskTarget = nullptr;
    UINT width = 0, height = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* mark = nullptr;
    ID3D11PixelShader* putBack = nullptr;
    ID3D11PixelShader* layAgain = nullptr;      // the jet's target boxes: made with the rest, used in its back seat alone
    ID3D11Buffer* layPlace = nullptr;
    ID3D11BlendState* over = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11BlendState* blend = nullptr;
    ID3D11DepthStencilState* depth = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    bool failed = false;
} g_key;
// This frame: the window's target as the HUD was drawn into it (held), its picture before the HUD.
ID3D11RenderTargetView* g_keyTarget = nullptr;
ID3D11Texture2D* g_keyTexture = nullptr;
std::atomic<uint32_t> g_keyFrames{0};

template <class T> void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

// The shaders and states once, the two copies of the window's size and format as it is.
bool EnsureKey(ID3D11Device* device, const D3D11_TEXTURE2D_DESC& target) {
    if (g_key.failed)
        return false;
    if (!g_key.mark) {
        auto compile = [&](const char* entry, const char* profile, ID3DBlob** out) {
            ID3DBlob* errors = nullptr;
            const bool ok = SUCCEEDED(D3DCompile(kKeyShader, sizeof(kKeyShader) - 1, "orange", nullptr, nullptr, entry,
                                                 profile, 0, 0, out, &errors));
            if (errors) {
                Log("Overlay: orange markers' shader %s: %s", entry, static_cast<const char*>(errors->GetBufferPointer()));
                errors->Release();
            }
            return ok;
        };
        ID3DBlob* vs = nullptr;
        ID3DBlob* mark = nullptr;
        ID3DBlob* putBack = nullptr;
        ID3DBlob* layAgain = nullptr;
        const bool ok =
            compile("VS", "vs_4_0", &vs) && compile("Mark", "ps_4_0", &mark) && compile("PutBack", "ps_4_0", &putBack) &&
            SUCCEEDED(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_key.vs)) &&
            SUCCEEDED(device->CreatePixelShader(mark->GetBufferPointer(), mark->GetBufferSize(), nullptr, &g_key.mark)) &&
            SUCCEEDED(device->CreatePixelShader(putBack->GetBufferPointer(), putBack->GetBufferSize(), nullptr,
                                                &g_key.putBack));
        // (Without these the orange comes off all the same, and isn't laid again.)
        D3D11_BUFFER_DESC placeDesc{7 * 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        D3D11_BLEND_DESC over{};
        over.RenderTarget[0] = {TRUE, D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD,
                                D3D11_COLOR_WRITE_ENABLE_ALL};
        if (!compile("LayAgain", "ps_4_0", &layAgain) ||
            FAILED(device->CreatePixelShader(layAgain->GetBufferPointer(), layAgain->GetBufferSize(), nullptr, &g_key.layAgain)) ||
            FAILED(device->CreateBuffer(&placeDesc, nullptr, &g_key.layPlace)) || FAILED(device->CreateBlendState(&over, &g_key.over)))
            Log("Overlay: the jet's target boxes can't be laid on their targets (no shader)");
        for (ID3DBlob* b : {vs, mark, putBack, layAgain})
            if (b)
                b->Release();
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        D3D11_DEPTH_STENCIL_DESC dd{};
        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = TRUE;
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        if (!ok || FAILED(device->CreateBlendState(&bd, &g_key.blend)) ||
            FAILED(device->CreateDepthStencilState(&dd, &g_key.depth)) ||
            FAILED(device->CreateRasterizerState(&rd, &g_key.raster)) || FAILED(device->CreateSamplerState(&sd, &g_key.sampler))) {
            g_key.failed = true;
            Log("Overlay: the orange markers can't be taken off (no shader)");
            return false;
        }
    }
    if (g_key.before && g_key.width == target.Width && g_key.height == target.Height && g_key.format == target.Format)
        return true;
    for (ID3D11ShaderResourceView*& v : g_key.views)
        Drop(v);
    Drop(g_key.maskTarget);
    Drop(g_key.before);
    Drop(g_key.after);
    Drop(g_key.mask);
    D3D11_TEXTURE2D_DESC d = target;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    d.CPUAccessFlags = 0;
    d.MiscFlags = 0;
    D3D11_TEXTURE2D_DESC m = d;
    m.Format = DXGI_FORMAT_R16_FLOAT;  // a lone orange pixel survives five mips (in 8 bits it rounds away)
    m.MipLevels = 0;  // all of them
    m.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    m.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    D3D11_RENDER_TARGET_VIEW_DESC mv{};
    mv.Format = DXGI_FORMAT_R16_FLOAT;
    mv.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
    if (FAILED(device->CreateTexture2D(&d, nullptr, &g_key.before)) || FAILED(device->CreateTexture2D(&d, nullptr, &g_key.after)) ||
        FAILED(device->CreateTexture2D(&m, nullptr, &g_key.mask)) ||
        FAILED(device->CreateShaderResourceView(g_key.before, nullptr, &g_key.views[0])) ||
        FAILED(device->CreateShaderResourceView(g_key.after, nullptr, &g_key.views[1])) ||
        FAILED(device->CreateShaderResourceView(g_key.mask, nullptr, &g_key.views[2])) ||
        FAILED(device->CreateRenderTargetView(g_key.mask, &mv, &g_key.maskTarget))) {
        for (ID3D11ShaderResourceView*& v : g_key.views)
            Drop(v);
        Drop(g_key.maskTarget);
        Drop(g_key.before);
        Drop(g_key.after);
        Drop(g_key.mask);
        g_key.failed = true;
        Log("Overlay: the orange markers can't be taken off (no copy of the window, format %d)", target.Format);
        return false;
    }
    g_key.width = target.Width, g_key.height = target.Height, g_key.format = target.Format;
    return true;
}

// Just before the frame's first HUD draw: the window's picture as it is.
void TakeBefore(ID3D11DeviceContext* ctx) {
    if (g_keyTarget || g_key.failed || ((g_keepOrange.load(std::memory_order_relaxed) || nametags::g_orange.load(std::memory_order_relaxed) || jethud::KeepOrange()) && !jethud::LayerReady()))
        return;
    ID3D11RenderTargetView* target = nullptr;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
        return;
    ID3D11Resource* resource = nullptr;
    target->GetResource(&resource);
    ID3D11Texture2D* texture = nullptr;
    if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)))) {
        D3D11_TEXTURE2D_DESC d;
        texture->GetDesc(&d);
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        if (device && d.SampleDesc.Count == 1 && d.MipLevels == 1 && d.ArraySize == 1 && EnsureKey(device, d)) {
            ctx->CopyResource(g_key.before, texture);
            g_keyTarget = target;  // held until Present
            target = nullptr;
            g_keyTexture = texture;
            texture = nullptr;
        }
        if (device)
            device->Release();
    }
    Drop(texture);
    Drop(resource);
    Drop(target);
}

// At Present: the HUD's orange put back to what was under it, and with a layer (the jet's back seat) laid again on its targets (hudScale, hudShift, hudDown: the
// HUD's place in the left eye).
void TakeOffOrange(ID3D11DeviceContext* ctx, IDXGISwapChain* swap, const jethud::Layer* layer, float hudScale, int hudShift, int hudDown) {
    if (!g_keyTarget)
        return;
    ctx->CopyResource(g_key.after, g_keyTexture);
    // The pipeline state this changes, put back afterwards (this runs inside the game's Present).
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ctx->OMGetRenderTargets(1, &rtv, &dsv);
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetViewports(&viewportCount, viewports);
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ctx->VSGetShader(&vs, nullptr, nullptr);
    ctx->PSGetShader(&ps, nullptr, nullptr);
    ctx->GSGetShader(&gs, nullptr, nullptr);
    ID3D11InputLayout* layout = nullptr;
    ctx->IAGetInputLayout(&layout);
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ctx->IAGetPrimitiveTopology(&topology);
    ID3D11ShaderResourceView* srvs[3] = {};
    ctx->PSGetShaderResources(0, 3, srvs);
    ID3D11SamplerState* sampler = nullptr;
    ctx->PSGetSamplers(0, 1, &sampler);
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0;
    ctx->OMGetBlendState(&blend, factor, &mask);
    ID3D11DepthStencilState* depth = nullptr;
    UINT ref = 0;
    ctx->OMGetDepthStencilState(&depth, &ref);
    ID3D11RasterizerState* raster = nullptr;
    ctx->RSGetState(&raster);

    const D3D11_VIEWPORT full{0.0f, 0.0f, static_cast<float>(g_key.width), static_cast<float>(g_key.height), 0.0f, 1.0f};
    ctx->RSSetViewports(1, &full);
    ctx->VSSetShader(g_key.vs, nullptr, 0);
    ctx->GSSetShader(nullptr, nullptr, 0);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->OMSetBlendState(g_key.blend, nullptr, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(g_key.depth, 0);
    ctx->RSSetState(g_key.raster);
    ctx->PSSetSamplers(0, 1, &g_key.sampler);
    // Where the HUD put orange, spread by the mask's mips...
    ID3D11ShaderResourceView* none[3] = {};
    ctx->PSSetShaderResources(0, 3, none);
    ctx->OMSetRenderTargets(1, &g_key.maskTarget, nullptr);
    ctx->PSSetShaderResources(0, 2, g_key.views);
    ctx->PSSetShader(g_key.mark, nullptr, 0);
    ctx->Draw(3, 0);
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    ctx->GenerateMips(g_key.views[2]);
    // ...and everything the HUD drew near it put back as it was.
    ctx->OMSetRenderTargets(1, &g_keyTarget, nullptr);
    ctx->PSSetShaderResources(0, 3, g_key.views);
    ctx->PSSetShader(g_key.putBack, nullptr, 0);
    ctx->Draw(3, 0);
    if (layer && g_key.layAgain && g_key.layPlace && g_key.over && g_key.width == 2 * g_key.height) {
        const float eyePixels = static_cast<float>(g_key.height);
        float constants[28] = {};
        for (int e = 0; e < 2; ++e)
            for (int r = 0; r < 3; ++r)
                std::memcpy(constants + 12 * e + 4 * r, layer->to[e] + 3 * r, 3 * sizeof(float));
        constants[24] = eyePixels, constants[25] = hudScale, constants[26] = static_cast<float>(hudShift), constants[27] = static_cast<float>(hudDown);
        ID3D11Buffer* was = nullptr;
        ctx->PSGetConstantBuffers(0, 1, &was);
        ctx->UpdateSubresource(g_key.layPlace, 0, nullptr, constants, 0, 0);
        ctx->PSSetConstantBuffers(0, 1, &g_key.layPlace);
        ctx->OMSetBlendState(g_key.over, nullptr, 0xFFFFFFFF);
        ctx->PSSetShader(g_key.layAgain, nullptr, 0);
        ctx->Draw(3, 0);
        ctx->PSSetConstantBuffers(0, 1, &was);
        Drop(was);
    }

    // "hudplace": the ammo and the compass brought in from the corners have the world's orange beside them now: their own boxes as the HUD drew them.
    eyefx::Rect corner[4];
    for (int i = 0, n = hudplace::CornerBoxes(corner); i < n; ++i) {
        const eyefx::Rect r = eyefx::Intersect(corner[i], {0, 0, static_cast<long>(g_key.width), static_cast<long>(g_key.height)});
        const D3D11_BOX box{static_cast<UINT>(r.left), static_cast<UINT>(r.top), 0, static_cast<UINT>(r.right), static_cast<UINT>(r.bottom), 1};
        if (box.right > box.left && box.bottom > box.top)
            ctx->CopySubresourceRegion(g_keyTexture, 0, box.left, box.top, 0, g_key.after, 0, &box);
    }

    ctx->PSSetShaderResources(0, 3, none);
    ctx->OMSetRenderTargets(1, &rtv, dsv);
    ctx->RSSetViewports(viewportCount, viewports);
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->GSSetShader(gs, nullptr, 0);
    ctx->IASetInputLayout(layout);
    ctx->IASetPrimitiveTopology(topology);
    ctx->PSSetShaderResources(0, 3, srvs);
    ctx->PSSetSamplers(0, 1, &sampler);
    ctx->OMSetBlendState(blend, factor, mask);
    ctx->OMSetDepthStencilState(depth, ref);
    ctx->RSSetState(raster);
    Drop(rtv);
    Drop(dsv);
    Drop(vs);
    Drop(ps);
    Drop(gs);
    Drop(layout);
    for (ID3D11ShaderResourceView*& v : srvs)
        Drop(v);
    Drop(sampler);
    Drop(blend);
    Drop(depth);
    Drop(raster);

    if (g_keyFrames.fetch_add(1, std::memory_order_relaxed) == 0) {
        ID3D11Texture2D* back = nullptr;
        const bool same = swap && SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(&back))) && back == g_keyTexture;
        Drop(back);
        Log("Overlay: the enemies' orange markers are taken off (the HUD drawn %s)",
            same ? "into the window's own picture" : "into a picture of its own: CHECK it reaches the window");
    }
    Drop(g_keyTarget);
    Drop(g_keyTexture);
}

// The window's pictures and overlays are small draws: a quad or two each (6 to 36 vertices or
// indices in the frames logged with weapon.txt "tail", 2026-10-30).
constexpr UINT kMostVertices = 600;

// This frame so far: how many eyes' pictures have gone onto the window (the left eye's first).
std::atomic<int> g_eyePictures{0};
// With "hudeye": how many of this frame's first two were an eye's own (the shader drawing it reads a picture an eye square, or half of one: behind the pause
// menu each view's picture is blurred at half its size and goes onto the window from there, PS 8a452af4fbd89cbf off 1200 x 1200 with an eye of 2400, read in
// Comrades on 2026-12-16). Both: the level as both views see it, or the main menu's own scene once a mission has put the VR view on, and what the game still
// draws onto the window is its HUD or a menu. A film's frame or a loading screen's has none, whatever the views are set to at that moment.
std::atomic<int> g_viewPictures{0};
// With "hudeye": how many of them came from a picture half an eye square, none an eye square among what their draw reads: the game's blur, behind the pause
// menu and in a death (2026-12-16, 08:54:39 and 08:47:56: both pictures of both so).
std::atomic<int> g_blurredPictures{0};
// The player's soldier, there at the last Present (SetSoldier): over a blur with him there lies the pause menu; a death's has the HUD, its markers too.
std::atomic<bool> g_soldier{false};
// The frame before's, as NewFrame found it (filmwatch.h: one alone is a film's frame).
std::atomic<int> g_lastFramePictures{0};
// How many of this frame's first two pictures came from the game's blur (as g_blurredPictures, but by WatchBlur's flag and not "hudeye"'s), and whether both
// of the frame before's did (LastFrameBlurred).
std::atomic<bool> g_watchBlur{false}, g_lastFrameBlurred{false};
std::atomic<int> g_blurSeen{0};
// A film on the headset's screen (weapon.txt "filmscreen 1", filmwatch.h): what the game draws over the film (its subtitles, the save icon) is
// drawn as the game draws it, once, not as a HUD with a copy for the right eye.
std::atomic<bool> g_film{false};

// Each eye's own effects on the window this frame (the damage tint, drawn right after each eye's
// picture), as the left eye's came: by pixel shader and vertex count. The right eye's are the same
// draws after its picture; anything else then is the HUD. (By shader alone, the screen's blood
// spatter, drawn once for the HUD with the tint's shader, went to the right eye only.)
struct EyeEffect {
    ID3D11PixelShader* ps;
    UINT count;
    uint64_t sum = 0;  // its checksum (shaders.h), for the census
};
std::mutex g_shadersMutex;
std::vector<EyeEffect> g_eyeEffects;
// This frame's own passes of the first view drawn into the left eye between the pictures (the depth of field, "fxreaders"): the second view's like them go
// into the right half only. Under g_shadersMutex.
std::vector<EyeEffect> g_ownPasses;
// This frame's checksums of the first view's effects that found their match after the second's picture (the census, "fxhold"). Under g_shadersMutex.
std::vector<uint64_t> g_matchedSums;

// The census: what it found since the last line, by kind and checksum. Under g_shadersMutex.
enum CensusKind { kAlone, kEyeReader, kOwnPass, kHeldKind, kDofFirstAlone, kDofSecondAlone, kCensusKinds };
const char* const kCensusNames[kCensusKinds] = {"drawn by the first view with no match after the second's picture",
                                                "read an eye's picture with an eye's viewport after the right eye's picture (drawn at the left and into the right half)",
                                                "a view's own pass (the left eye's between the pictures, the right half only after)",
                                                "held for the right eye (fxhold)",
                                                "a depth of field composite drawn by the first view alone (the left eye's own, none in the right)",
                                                "a depth of field composite drawn by the second view alone (as before: an eye's viewport into both eyes, the window's into the "
                                                "right half)"};
struct CensusRow {
    uint64_t sum;
    uint8_t kind;
    UINT vertices;
    uint32_t count;      // since the last line
    ULONGLONG logged;    // when it was last in a line (0 never)
};
constexpr size_t kMostCensusRows = 32;
std::vector<CensusRow> g_censusRows;
// The first view's effects that went without a match, frames running, by checksum ("fxhold" holds one at 3). Under g_shadersMutex.
struct Streak {
    uint64_t sum;
    int frames;
};
std::vector<Streak> g_streaks;
constexpr int kHoldAfter = 3;

void CensusAdd(uint64_t sum, CensusKind kind, UINT vertices) {
    if (!g_census.load(std::memory_order_relaxed))
        return;
    for (CensusRow& r : g_censusRows)
        if (r.sum == sum && r.kind == kind && r.vertices == vertices) {
            ++r.count;
            return;
        }
    if (g_censusRows.size() < kMostCensusRows)
        g_censusRows.push_back({sum, static_cast<uint8_t>(kind), vertices, 1, 0});
}

int StreakOf(uint64_t sum) {
    for (const Streak& s : g_streaks)
        if (s.sum == sum)
            return s.frames;
    return 0;
}
// Pixel shaders of the HUD that read a picture of an eye's scene (an eye's size, a half or a
// quarter of it; the HUD's own pictures are 1024 square): true for those, asked once each.
std::unordered_map<ID3D11PixelShader*, bool> g_readsScene;

std::atomic<int> g_logged{0};
// weapon.txt "tail": the next frame's choices logged (1 asked, 2 this frame). "hudfix N": an
// experiment for the ammo counter that came out in the right eye only (2026-10-30): 1 = the left
// eye's copy drawn without the depth-stencil view.
std::atomic<int> g_logFrame{0};
std::atomic<int> g_hudFix{0};
// HUD draws after the right eye's picture, and the right eye's copies of them, counted for a log
// line once a second (tools/selftest.ps1 checks they match: the HUD in both eyes).
std::atomic<uint32_t> g_hudDraws{0}, g_hudCopies{0};
// With "hudeye": those of them that came with the window's viewport and were laid into the eye's square, for the same line: all of them or none, by what drew
// last. None while a damage effect's pass, the gas mask's or a level's own leaves an eye's viewport to them (2642 of the 3962 s of Comrades logged on
// 2026-12-16; all in 1146, some in 174).
std::atomic<uint32_t> g_hudLaid{0};
// weapon.txt "hudskip 10-19 40": the HUD's draws with those numbers in the frame (from 0, in the
// order the game draws them) left out, to tell which is which (the crosshair, 2026-10-31).
constexpr int kSkippable = 256;
std::atomic<uint64_t> g_hudSkip[kSkippable / 64] = {};
std::atomic<int> g_hudIndex{0};
// weapon.txt "hudskiptex 64x32 4096x128": the HUD's draws whose first texture is that size left out
// (sizes stay from run to run; the pointers don't).
std::atomic<uint32_t> g_hudSkipTex[4] = {};  // width << 16 | height, 0 unused

// The HUD grab (hudgrab.h, issue #53): a rectangle of the HUD's own layout drawn again, unplaced, into a picture of the mod's own (the minimap, for the
// left wrist). g_grabMutex guards both (the draws' thread and Present's).
std::mutex g_grabMutex;
struct GrabWant {
    bool on = false;
    hudgrab::Rect rect;
    float cornerWide = 0.0f, cornerTall = 0.0f;  // > 0: the rectangle is the bottom-left corner this big in the viewport's heights (hudgrab BottomLeft)
    int width = 0;
    bool hide = false;  // the rectangle also left out of the eyes' copies (DrawOutside)
    int holeCount = 0;  // > 0: these instead (SetHudGrabHoles)
    hudgrab::Rect holes[2];
    bool extra = false;  // SetHudExtraHole's, whatever the grab
    hudgrab::Rect extraHole;
    hudgrab::Rect For(const D3D11_VIEWPORT& vp) const {
        return cornerWide > 0.0f ? hudgrab::BottomLeft(cornerWide, cornerTall, vp.Height > 0.0f ? vp.Width / vp.Height : 0.0f) : rect;
    }
} g_grabWant;
struct GrabPicture {
    ID3D11Texture2D* tex = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    int w = 0, h = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    uint32_t frame = 0;  // g_frameNumber when it was last cleared and drawn into
    int draws = 0;       // HUD draws drawn into it that frame
    bool failed = false;
} g_grab;
std::atomic<uint32_t> g_frameNumber{1};  // counted by NewFrame

// The size of the pixel shader's first texture (width << 16 | height), 0 none.
uint32_t FirstTextureSize(ID3D11DeviceContext* ctx, DXGI_FORMAT* format = nullptr) {
    if (format)
        *format = DXGI_FORMAT_UNKNOWN;
    ID3D11ShaderResourceView* view = nullptr;
    ctx->PSGetShaderResources(0, 1, &view);
    if (!view)
        return 0;
    uint32_t size = 0;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    ID3D11Texture2D* texture = nullptr;
    if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)))) {
        D3D11_TEXTURE2D_DESC td;
        texture->GetDesc(&td);
        size = td.Width << 16 | (td.Height & 0xFFFF);
        if (format)
            *format = td.Format;
        texture->Release();
    }
    if (resource)
        resource->Release();
    view->Release();
    return size;
}

// The texture in the pixel shader's first slot: its description, and a 16x16 BC3 sheet's mark (hudmarks.h: what its making found it to be; kNone
// otherwise). False with no texture there.
bool FirstTextureDesc(ID3D11DeviceContext* ctx, D3D11_TEXTURE2D_DESC& td, hudmarks::Mark& mark) {
    mark = hudmarks::kNone;
    ID3D11ShaderResourceView* view = nullptr;
    ctx->PSGetShaderResources(0, 1, &view);
    if (!view)
        return false;
    bool have = false;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    ID3D11Texture2D* texture = nullptr;
    if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)))) {
        texture->GetDesc(&td);
        have = true;
        if (hudmarks::Sheet16(td.Width, td.Height, static_cast<int>(td.Format), td.MipLevels, td.ArraySize) ||
            hudmarks::ArcsSheet(td.Width, td.Height, static_cast<int>(td.Format), td.MipLevels, td.ArraySize)) {
            uint8_t value = 0;
            UINT size = sizeof(value);
            if (SUCCEEDED(texture->GetPrivateData(hudmarks::kMarkGuid, &size, &value)) && size == sizeof(value) &&
                (value == hudmarks::kHitIndicator || value == hudmarks::kOther || value == hudmarks::kDamageArcs))
                mark = static_cast<hudmarks::Mark>(value);
        }
        texture->Release();
    }
    if (resource)
        resource->Release();
    view->Release();
    return have;
}

// A draw of the game's hit indicator left out (Draw): counted for the second's line, said once a run, and with "tail" draw by draw.
std::atomic<uint32_t> g_hitMarksOut{0};
void NoteHitMarkOut(int index, UINT count, hudmarks::Mark mark) {
    g_hitMarksOut.fetch_add(1, std::memory_order_relaxed);
    const char* const how = mark == hudmarks::kHitIndicator ? "its 16x16 sheet known by its data" : "a 16x16 BC3 sheet with no mark, by its size";
    static std::atomic<bool> s_said{false};
    if (!s_said.exchange(true))
        Log("Overlay: the game's hit indicator (the X round the middle of the view at a hit) left out of the HUD: %s (weapon.txt hitmarkers 1 keeps it)", how);
    if (g_logFrame.load(std::memory_order_relaxed) == 2)
        Log("Overlay: HUD draw %d (%u) left out: the game's hit indicator (%s)", index, count, how);
}

// A small RGBA texture's first mip read back and written as a 32-bit .bmp beside the DLL
// (hudtex_<draw>.bmp), with its average colour where it isn't see-through logged.
void SaveSmallTexture(ID3D11DeviceContext* ctx, ID3D11Texture2D* texture, const D3D11_TEXTURE2D_DESC& td, int index) {
    ID3D11Device* device = nullptr;
    texture->GetDevice(&device);
    D3D11_TEXTURE2D_DESC sd = td;
    sd.MipLevels = 1;
    sd.ArraySize = 1;
    sd.Usage = D3D11_USAGE_STAGING;
    sd.BindFlags = 0;
    sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    sd.MiscFlags = 0;
    ID3D11Texture2D* copy = nullptr;
    if (device && SUCCEEDED(device->CreateTexture2D(&sd, nullptr, &copy))) {
        ctx->CopySubresourceRegion(copy, 0, 0, 0, 0, texture, 0, nullptr);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(ctx->Map(copy, 0, D3D11_MAP_READ, 0, &mapped))) {
            std::vector<uint8_t> pixels(td.Width * td.Height * 4);
            double sum[3] = {}, weight = 0;
            for (UINT y = 0; y < td.Height; ++y)
                for (UINT x = 0; x < td.Width; ++x) {
                    const uint8_t* p = static_cast<const uint8_t*>(mapped.pData) + y * mapped.RowPitch + x * 4;
                    uint8_t* q = &pixels[((td.Height - 1 - y) * td.Width + x) * 4];  // bottom-up, BGRA
                    q[0] = p[2], q[1] = p[1], q[2] = p[0], q[3] = p[3];
                    for (int c = 0; c < 3; ++c)
                        sum[c] += p[c] * (p[3] / 255.0);
                    weight += p[3] / 255.0;
                }
            ctx->Unmap(copy, 0);
            wchar_t path[MAX_PATH];
            HMODULE self = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(&SaveSmallTexture), &self);
            GetModuleFileNameW(self, path, MAX_PATH);
            if (wchar_t* slash = wcsrchr(path, L'\\'))
                swprintf_s(slash + 1, MAX_PATH - (slash + 1 - path), L"hudtex_%d.bmp", index);
            FILE* f = nullptr;
            if (_wfopen_s(&f, path, L"wb") == 0 && f) {
                BITMAPFILEHEADER fh{};
                BITMAPINFOHEADER ih{};
                ih.biSize = sizeof(ih);
                ih.biWidth = static_cast<LONG>(td.Width);
                ih.biHeight = static_cast<LONG>(td.Height);
                ih.biPlanes = 1;
                ih.biBitCount = 32;
                fh.bfType = 0x4D42;
                fh.bfOffBits = sizeof(fh) + sizeof(ih);
                fh.bfSize = fh.bfOffBits + static_cast<DWORD>(pixels.size());
                fwrite(&fh, sizeof(fh), 1, f);
                fwrite(&ih, sizeof(ih), 1, f);
                fwrite(pixels.data(), 1, pixels.size(), f);
                fclose(f);
            }
            Log("Overlay: HUD draw %d texture saved (hudtex_%d.bmp); its colour where drawn: %.0f %.0f %.0f", index,
                index, weight > 0 ? sum[0] / weight : 0.0, weight > 0 ? sum[1] / weight : 0.0,
                weight > 0 ? sum[2] / weight : 0.0);
        }
        copy->Release();
    }
    if (device)
        device->Release();
}

// A buffer's bytes [offset, offset + size) read back through a staging copy.
bool ReadBuffer(ID3D11DeviceContext* ctx, ID3D11Buffer* buffer, UINT offset, UINT size, void* out) {
    D3D11_BUFFER_DESC desc;
    buffer->GetDesc(&desc);
    if (!size || offset + size > desc.ByteWidth)
        return false;
    ID3D11Device* device = nullptr;
    buffer->GetDevice(&device);
    D3D11_BUFFER_DESC sd{};
    sd.ByteWidth = (size + 15) & ~15u;
    sd.Usage = D3D11_USAGE_STAGING;
    sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Buffer* copy = nullptr;
    bool ok = false;
    if (device && SUCCEEDED(device->CreateBuffer(&sd, nullptr, &copy))) {
        const D3D11_BOX box{offset, 0, 0, offset + size, 1, 1};
        ctx->CopySubresourceRegion(copy, 0, 0, 0, 0, buffer, 0, &box);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(ctx->Map(copy, 0, D3D11_MAP_READ, 0, &mapped))) {
            std::memcpy(out, mapped.pData, size);
            ctx->Unmap(copy, 0);
            ok = true;
        }
        copy->Release();
    }
    if (device)
        device->Release();
    return ok;
}

// weapon.txt "tail": a small HUD draw's vertices, raw (a vertex colour would tell the markers apart).
void LogHudVertices(ID3D11DeviceContext* ctx, int index, UINT count, UINT start, INT base) {
    ID3D11Buffer* ib = nullptr;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    UINT ibOffset = 0;
    ctx->IAGetIndexBuffer(&ib, &format, &ibOffset);
    ID3D11Buffer* vbs[4] = {};
    UINT strides[4] = {}, offsets[4] = {};
    ctx->IAGetVertexBuffers(0, 4, vbs, strides, offsets);
    const UINT indexSize = format == DXGI_FORMAT_R32_UINT ? 4 : 2;
    uint8_t raw[48] = {};
    if (ib && ReadBuffer(ctx, ib, ibOffset + start * indexSize, count * indexSize, raw)) {
        UINT first = indexSize == 4 ? *reinterpret_cast<uint32_t*>(raw) : *reinterpret_cast<uint16_t*>(raw);
        for (int s = 0; s < 4; ++s) {  // each stream the draw reads
            const UINT stride = strides[s];
            uint8_t v[64] = {};
            if (!vbs[s] || !stride || stride > 64 || !ReadBuffer(ctx, vbs[s], offsets[s] + (first + base) * stride, stride, v))
                continue;
            char line[400];
            int used = 0;
            for (UINT i = 0; i < stride / 4 && used < 360; ++i) {
                float f;
                std::memcpy(&f, v + i * 4, 4);
                used += snprintf(line + used, sizeof(line) - used, " %08X(%.3g)", *reinterpret_cast<uint32_t*>(v + i * 4), f);
            }
            Log("Overlay: HUD draw %d first vertex, stream %d (stride %u):%s", index, s, stride, line);
        }
    }
    if (ib)
        ib->Release();
    for (ID3D11Buffer* vb : vbs)
        if (vb)
            vb->Release();
}

// weapon.txt "tail": a HUD draw's constants, read back through a staging copy (a stall: the one
// frame logged only): the first floats of the pixel and vertex shaders' first two buffers, and the
// first texture's size. To tell the HUD's pieces apart by their colour (the orange enemy markers,
// 2026-10-31).
void LogHudConstants(ID3D11DeviceContext* ctx, int index) {
    // Direct3D 11.1 binds a part of a constant buffer (the HUD's draws: the start of their 12800-byte
    // buffer held the same post-processing numbers for every one of them): where each slot's starts.
    UINT psFirst[2] = {}, vsFirst[2] = {};
    ID3D11DeviceContext1* ctx1 = nullptr;
    if (SUCCEEDED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1)))) {
        ID3D11Buffer* b[2] = {};
        UINT count[2] = {};
        ctx1->PSGetConstantBuffers1(0, 2, b, psFirst, count);
        for (ID3D11Buffer* x : b)
            if (x)
                x->Release();
        ctx1->VSGetConstantBuffers1(0, 2, b, vsFirst, count);
        for (ID3D11Buffer* x : b)
            if (x)
                x->Release();
        ctx1->Release();
    }
    auto dump = [&](ID3D11Buffer* buffer, const char* stage, int slot) {
        const UINT first = (stage[0] == 'P' ? psFirst : vsFirst)[slot] * 16;  // bytes
        if (!buffer)
            return;
        D3D11_BUFFER_DESC desc;
        buffer->GetDesc(&desc);
        ID3D11Device* device = nullptr;
        buffer->GetDevice(&device);
        D3D11_BUFFER_DESC staging = desc;
        staging.Usage = D3D11_USAGE_STAGING;
        staging.BindFlags = 0;
        staging.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        staging.MiscFlags = 0;
        ID3D11Buffer* copy = nullptr;
        if (device && SUCCEEDED(device->CreateBuffer(&staging, nullptr, &copy))) {
            ctx->CopyResource(copy, buffer);
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (SUCCEEDED(ctx->Map(copy, 0, D3D11_MAP_READ, 0, &mapped))) {
                const UINT at = first < desc.ByteWidth ? first : 0;
                const auto* f = reinterpret_cast<const float*>(static_cast<const uint8_t*>(mapped.pData) + at);
                char line[400];
                int used = 0;
                for (UINT i = 0; i < std::min<UINT>((desc.ByteWidth - at) / 4, 24) && used < 360; ++i)
                    used += snprintf(line + used, sizeof(line) - used, " %.3g", f[i]);
                Log("Overlay: HUD draw %d %s constants %d (%u bytes, from %u):%s", index, stage, slot, desc.ByteWidth, at,
                    line);
                ctx->Unmap(copy, 0);
            }
            copy->Release();
        }
        if (device)
            device->Release();
    };
    ID3D11Buffer* ps[2] = {};
    ID3D11Buffer* vs[2] = {};
    ctx->PSGetConstantBuffers(0, 2, ps);
    ctx->VSGetConstantBuffers(0, 2, vs);
    for (int i = 0; i < 2; ++i) {
        dump(ps[i], "PS", i);
        dump(vs[i], "VS", i);
        if (ps[i])
            ps[i]->Release();
        if (vs[i])
            vs[i]->Release();
    }
    ID3D11ShaderResourceView* view = nullptr;
    ctx->PSGetShaderResources(0, 1, &view);
    if (view) {
        ID3D11Resource* resource = nullptr;
        view->GetResource(&resource);
        D3D11_TEXTURE2D_DESC td{};
        ID3D11Texture2D* texture = nullptr;
        if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)))) {
            texture->GetDesc(&td);
            // A small uncompressed picture (the markers' are 128x64) is saved beside the DLL as
            // hudtex_<draw>.bmp, to see which marker it is, and its average colour logged.
            if (td.Format == DXGI_FORMAT_R8G8B8A8_UNORM && td.Width <= 256 && td.Height <= 256)
                SaveSmallTexture(ctx, texture, td, index);
            texture->Release();
        }
        if (resource)
            resource->Release();
        view->Release();
        Log("Overlay: HUD draw %d texture %p %ux%u format %d", index, static_cast<void*>(resource), td.Width, td.Height,
            td.Format);
    }
}

// The draw with no depth-stencil view bound (no depth or stencil test).
void DrawWithoutDepth(ID3D11DeviceContext* ctx, const std::function<void()>& draw) {
    ID3D11RenderTargetView* target = nullptr;
    ID3D11DepthStencilView* depth = nullptr;
    ctx->OMGetRenderTargets(1, &target, &depth);
    if (!depth) {
        draw();
    } else {
        ctx->OMSetRenderTargets(1, &target, nullptr);
        draw();
        ctx->OMSetRenderTargets(1, &target, depth);
        depth->Release();
    }
    if (target)
        target->Release();
}

bool Blended(ID3D11DeviceContext* ctx) {
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4];
    UINT mask = 0;
    ctx->OMGetBlendState(&blend, factor, &mask);
    bool blended = false;
    if (blend) {
        D3D11_BLEND_DESC desc;
        blend->GetDesc(&desc);
        blended = desc.RenderTarget[0].BlendEnable != FALSE;
        blend->Release();
    }
    return blended;
}

// The size of what a view is of: the window is twice as wide as high.
bool OfWindow(ID3D11View* view) {
    bool window = false;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    ID3D11Texture2D* texture = nullptr;
    if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)))) {
        D3D11_TEXTURE2D_DESC desc;
        texture->GetDesc(&desc);
        window = desc.Width == 2 * desc.Height;
        texture->Release();
    }
    if (resource)
        resource->Release();
    return window;
}

// The render target's.
bool OnWindow(ID3D11DeviceContext* ctx) {
    ID3D11RenderTargetView* target = nullptr;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
        return false;
    const bool window = OfWindow(target);
    target->Release();
    return window;
}

// "hudeye": the same for a draw in the HUD's time, with no render target (a mask into the stencil alone: none seen, the HUD's masks come with the window's) by
// the depth-stencil view's.
bool OntoWindow(ID3D11DeviceContext* ctx) {
    ID3D11RenderTargetView* target = nullptr;
    ID3D11DepthStencilView* depth = nullptr;
    ctx->OMGetRenderTargets(1, &target, &depth);
    const bool window = target ? OfWindow(target) : depth && OfWindow(depth);
    if (target)
        target->Release();
    if (depth)
        depth->Release();
    return window;
}

ID3D11PixelShader* PixelShader(ID3D11DeviceContext* ctx) {
    ID3D11PixelShader* ps = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    if (ps)
        ps->Release();  // only its address is kept, to compare
    return ps;
}

// A sheet of the HUD's own, whatever its size: one channel of 8 bits (its letters': 1024 square, half of a 2048 px eye) or block-compressed (its icons').
bool SheetFormat(DXGI_FORMAT f) {
    return (f >= DXGI_FORMAT_R8_TYPELESS && f <= DXGI_FORMAT_A8_UNORM) || (f >= DXGI_FORMAT_BC1_TYPELESS && f <= DXGI_FORMAT_BC5_SNORM) ||
           (f >= DXGI_FORMAT_BC6H_TYPELESS && f <= DXGI_FORMAT_BC7_UNORM_SRGB);
}

// Whether the pixel shader has a picture an eye square in one of its first eight slots, or one a half, a quarter of it, down to an eye over least. (With
// "hudeye" a sheet of the HUD's is never one: with an eye of 2048 px its letters were taken for the second view's own pass, in the right eye alone.)
bool ReadsSquare(ID3D11DeviceContext* ctx, UINT eye, UINT least) {
    const bool sheetsToo = HudEye() <= 0;
    bool scene = false;
    ID3D11ShaderResourceView* views[8] = {};
    ctx->PSGetShaderResources(0, 8, views);
    for (ID3D11ShaderResourceView* v : views) {
        if (!v)
            continue;
        ID3D11Resource* resource = nullptr;
        v->GetResource(&resource);
        ID3D11Texture2D* texture = nullptr;
        if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)))) {
            D3D11_TEXTURE2D_DESC desc;
            texture->GetDesc(&desc);
            for (UINT part = 1; part <= least; part *= 2)
                scene = scene || (desc.Width == eye / part && desc.Height == eye / part && (sheetsToo || !SheetFormat(desc.Format)));
            texture->Release();
        }
        if (resource)
            resource->Release();
        v->Release();
    }
    return scene;
}

bool ReadsScene(ID3D11DeviceContext* ctx, UINT eye) {
    ID3D11PixelShader* ps = PixelShader(ctx);
    if (!ps)
        return false;
    {
        std::lock_guard lock(g_shadersMutex);
        auto it = g_readsScene.find(ps);
        if (it != g_readsScene.end())
            return it->second;
    }
    const bool scene = ReadsSquare(ctx, eye, 4);
    std::lock_guard lock(g_shadersMutex);
    g_readsScene[ps] = scene;
    return scene;
}

// A picture an eye wide to draw the right eye's things in, as they come out at the window's left
// edge, before they go into its right half.
ID3D11Texture2D* g_half = nullptr;
ID3D11RenderTargetView* g_halfView = nullptr;
UINT g_halfWidth = 0, g_halfHeight = 0;
DXGI_FORMAT g_halfFormat = DXGI_FORMAT_UNKNOWN;

bool HalfTarget(ID3D11Device* device, const D3D11_TEXTURE2D_DESC& window) {
    const UINT width = window.Width / 2;
    if (g_half && g_halfWidth == width && g_halfHeight == window.Height && g_halfFormat == window.Format)
        return true;
    if (g_halfView)
        g_halfView->Release(), g_halfView = nullptr;
    if (g_half)
        g_half->Release(), g_half = nullptr;
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = window.Height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = window.Format;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &g_half)) ||
        FAILED(device->CreateRenderTargetView(g_half, nullptr, &g_halfView))) {
        if (g_half)
            g_half->Release(), g_half = nullptr;
        Log("Overlay: no %ux%u picture for the right eye", width, window.Height);
        return false;
    }
    g_halfWidth = width, g_halfHeight = window.Height, g_halfFormat = window.Format;
    return true;
}

// ---- The HUD placed: its viewport scaled about the eye's middle and moved, clipped to its eye ----
// The game's rasterizer states with the scissor test on (a HUD draw moved toward the other eye must not spill into it): made once for each of the game's,
// which is held while it's in the table, so its pointer can't come back as another state's.
struct ClipClone {
    ID3D11RasterizerState* from;  // the game's (null: the default state), held
    ID3D11RasterizerState* clone;
};
std::mutex g_cloneMutex;
std::vector<ClipClone> g_clipClones;
constexpr size_t kMostClipClones = 64;

ID3D11RasterizerState* ScissorClone(ID3D11DeviceContext* ctx, ID3D11RasterizerState* from) {
    std::lock_guard lock(g_cloneMutex);
    for (const ClipClone& c : g_clipClones)
        if (c.from == from)
            return c.clone;
    if (g_clipClones.size() >= kMostClipClones)
        return nullptr;
    D3D11_RASTERIZER_DESC d{};
    if (from) {
        from->GetDesc(&d);
    } else {
        d.FillMode = D3D11_FILL_SOLID;
        d.CullMode = D3D11_CULL_BACK;
        d.DepthClipEnable = TRUE;
    }
    d.ScissorEnable = TRUE;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    ID3D11RasterizerState* clone = nullptr;
    if (device) {
        device->CreateRasterizerState(&d, &clone);
        device->Release();
    }
    if (!clone)
        return nullptr;
    if (from)
        from->AddRef();
    g_clipClones.push_back({from, clone});
    return clone;
}

// A HUD draw drawn again into the grab's picture (hudgrab.h, #53): its viewport moved and scaled so the wanted rectangle of the layout fills the picture,
// the game's own scissor rectangle with it, no depth (the HUD's depth tests have nothing of the picture's to test against). The picture is cleared at the
// frame's first. Everything changed is put back. Under g_grabMutex.
void GrabHud(ID3D11DeviceContext* ctx, const std::function<void()>& draw, const D3D11_VIEWPORT& viewport) {
    std::lock_guard lock(g_grabMutex);
    if (!g_grabWant.on || g_grab.failed)
        return;
    // Only the draws into the window (the caller's OnWindow), laid out for both eyes side by side or squeezed into one eye's square of it (hudgrab
    // LaidOut). Some of the HUD's draws go into a 1024x1024 picture of its own first (the bench 2026-12-03, likely the minimap's): grabbed too, the
    // picture was made again at each change of size and so cleared, a black grab.
    const hudgrab::View drawn{viewport.TopLeftX, viewport.TopLeftY, viewport.Width, viewport.Height}, laid = hudgrab::LaidOut(drawn);
    if (!(laid.w > 0.0f) || std::fabs(laid.w - 2.0f * laid.h) > 1.0f)
        return;
    hudgrab::Plan plan;
    const hudgrab::Rect want = g_grabWant.For(viewport);
    if (!hudgrab::PlanFor(laid, want, g_grabWant.width, plan))
        return;
    ID3D11RenderTargetView* rtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtvs, &dsv);
    const auto release = [&] {
        for (ID3D11RenderTargetView*& r : rtvs)
            Drop(r);
        Drop(dsv);
    };
    if (!rtvs[0]) {
        release();
        return;
    }
    D3D11_RENDER_TARGET_VIEW_DESC rd{};
    rtvs[0]->GetDesc(&rd);
    if (!g_grab.tex || g_grab.w != plan.width || g_grab.h != plan.height || g_grab.format != rd.Format) {
        Drop(g_grab.srv), Drop(g_grab.rtv), Drop(g_grab.tex);
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(plan.width);
        td.Height = static_cast<UINT>(plan.height);
        td.MipLevels = td.ArraySize = 1;
        td.Format = rd.Format;
        td.SampleDesc.Count = 1;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        const bool ok = device && SUCCEEDED(device->CreateTexture2D(&td, nullptr, &g_grab.tex)) &&
                        SUCCEEDED(device->CreateRenderTargetView(g_grab.tex, nullptr, &g_grab.rtv)) &&
                        SUCCEEDED(device->CreateShaderResourceView(g_grab.tex, nullptr, &g_grab.srv));
        Drop(device);
        if (!ok) {
            Drop(g_grab.srv), Drop(g_grab.rtv), Drop(g_grab.tex);
            g_grab.failed = true;
            Log("Overlay: the HUD grab's picture (%dx%d, format %d) couldn't be made: nothing grabbed", plan.width, plan.height, static_cast<int>(rd.Format));
            release();
            return;
        }
        g_grab.w = plan.width, g_grab.h = plan.height, g_grab.format = rd.Format;
        Log("Overlay: the HUD grab: %.3f %.3f to %.3f %.3f of the HUD's viewport (%.0fx%.0f) into %dx%d (format %d)", want.x0, want.y0,
            want.x1, want.y1, viewport.Width, viewport.Height, plan.width, plan.height, static_cast<int>(rd.Format));
    }
    const uint32_t frame = g_frameNumber.load(std::memory_order_relaxed);
    if (g_grab.frame != frame) {
        // See-through: what the HUD draws over it is all the picture holds (premultiplied, as the wrist panel paints it).
        const float none[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        ctx->ClearRenderTargetView(g_grab.rtv, none);
        g_grab.frame = frame;
        g_grab.draws = 0;
    }
    ID3D11RasterizerState* rs = nullptr;
    ctx->RSGetState(&rs);
    bool scissorOn = false;
    if (rs) {
        D3D11_RASTERIZER_DESC d;
        rs->GetDesc(&d);
        scissorOn = d.ScissorEnable != FALSE;
    }
    D3D11_RECT saved[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT savedCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetScissorRects(&savedCount, saved);
    bool inside = true;
    D3D11_RECT cut{};
    if (scissorOn) {
        const hudgrab::Pixels s = hudgrab::ScissorFor(
            plan, savedCount ? hudgrab::LaidOut(drawn, {saved[0].left, saved[0].top, saved[0].right, saved[0].bottom}) : hudgrab::Pixels{});
        cut = {s.left, s.top, s.right, s.bottom};
        inside = s.left < s.right && s.top < s.bottom;
    }
    if (inside) {
        ctx->OMSetRenderTargets(1, &g_grab.rtv, nullptr);
        const D3D11_VIEWPORT moved{plan.viewport.x, plan.viewport.y, plan.viewport.w, plan.viewport.h, viewport.MinDepth, viewport.MaxDepth};
        ctx->RSSetViewports(1, &moved);
        if (scissorOn)
            ctx->RSSetScissorRects(1, &cut);
        draw();
        ++g_grab.draws;
        ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtvs, dsv);
        ctx->RSSetViewports(1, &viewport);
        if (scissorOn)
            ctx->RSSetScissorRects(savedCount, savedCount ? saved : nullptr);
    }
    Drop(rs);
    release();
}

// The draw with its viewport sized about the eye's middle and moved as m says, and dx more across and dy down, its scissor rectangle alike, clipped to [clipLeft, clipRight) across.
// False (nothing drawn) when no state with the scissor test on can be had: the caller draws as before.
bool DrawPlaced(ID3D11DeviceContext* ctx, const std::function<void()>& draw, const D3D11_VIEWPORT& viewport, float eye, const eyefx::Moved& m, float dx, float dy, LONG clipLeft,
                LONG clipRight) {
    ID3D11RasterizerState* rs = nullptr;
    ctx->RSGetState(&rs);
    bool scissorOn = false;
    if (rs) {
        D3D11_RASTERIZER_DESC d;
        rs->GetDesc(&d);
        scissorOn = d.ScissorEnable != FALSE;
    }
    ID3D11RasterizerState* clipping = scissorOn ? rs : ScissorClone(ctx, rs);
    if (!clipping) {
        if (rs)
            rs->Release();
        return false;
    }
    D3D11_RECT saved[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT savedCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetScissorRects(&savedCount, saved);
    // Down to the eye's own rows (the HUD is laid out in its square): a rectangle reaching past D3D11's viewport bounds (+-32768) is one a driver isn't
    // promised to clamp (the review of 2e323f2: +-2^20 before, which WARP took).
    const eyefx::Rect clip{clipLeft, 0, clipRight, static_cast<LONG>(eye)};
    eyefx::Rect r = clip;
    if (scissorOn) {
        // The game's own rectangle placed with what it cuts (none set: nothing drawn, as the game's own draw).
        const eyefx::Rect game = savedCount ? eyefx::Rect{saved[0].left, saved[0].top, saved[0].right, saved[0].bottom} : eyefx::Rect{0, 0, 0, 0};
        r = eyefx::Intersect(eyefx::PlaceRect(game, eye, m.kx, m.ky, m.dx + dx, m.dy + dy), clip);
    }
    const D3D11_RECT rect{r.left, r.top, r.right, r.bottom};
    const eyefx::Viewport p = eyefx::Place({viewport.TopLeftX, viewport.TopLeftY, viewport.Width, viewport.Height}, eye, m.kx, m.ky, m.dx + dx, m.dy + dy);
    const D3D11_VIEWPORT placed{p.x, p.y, p.w, p.h, viewport.MinDepth, viewport.MaxDepth};
    ctx->RSSetViewports(1, &placed);
    if (clipping != rs)
        ctx->RSSetState(clipping);
    ctx->RSSetScissorRects(1, &rect);
    draw();
    ctx->RSSetViewports(1, &viewport);
    if (clipping != rs)
        ctx->RSSetState(rs);
    ctx->RSSetScissorRects(savedCount, savedCount ? saved : nullptr);
    if (rs)
        rs->Release();
    return true;
}

// The rectangles to be left out of the eyes' copies for this draw's viewport (SetHudGrabCorner's hide: its corner; SetHudGrabHoles: those two;
// SetHudExtraHole's after them): how many, 0 none.
int HolesWanted(const D3D11_VIEWPORT& viewport, hudgrab::Rect (&holes)[3]) {
    std::lock_guard lock(g_grabMutex);
    int n = 0;
    if (g_grabWant.on && g_grabWant.holeCount > 0) {
        for (int i = 0; i < g_grabWant.holeCount && i < 2; ++i)
            holes[n++] = g_grabWant.holes[i];
    } else if (g_grabWant.on && g_grabWant.hide) {
        holes[n++] = g_grabWant.For(viewport);
    }
    if (g_grabWant.extra)
        holes[n++] = g_grabWant.extraHole;
    return n;
}

// The draw with a rectangle of its layout (shares of the viewport set when it's drawn: an eye's copy, placed or moved) left out (#53: the minimap,
// on the left wrist instead): drawn once for each band of the scissor rectangle round it (hudgrab Outside), with the scissor test on. A draw whose
// rectangle doesn't meet the hole is drawn once as it was; one the hole covers isn't drawn. Everything set is put back.
void DrawOutside(ID3D11DeviceContext* ctx, const std::function<void()>& draw, const hudgrab::Rect& hole) {
    D3D11_VIEWPORT vp{};
    UINT vps = 1;
    ctx->RSGetViewports(&vps, &vp);
    ID3D11RasterizerState* rs = nullptr;
    ctx->RSGetState(&rs);
    bool scissorOn = false;
    if (rs) {
        D3D11_RASTERIZER_DESC d;
        rs->GetDesc(&d);
        scissorOn = d.ScissorEnable != FALSE;
    }
    D3D11_RECT saved[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT savedCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetScissorRects(&savedCount, saved);
    // What the draw may touch: the game's (or the eye copy's) scissor rectangle, or without one the viewport (D3D11's bounds: +-32768).
    hudgrab::Pixels clip{std::max(-32768L, static_cast<long>(std::floor(vp.TopLeftX))), std::max(-32768L, static_cast<long>(std::floor(vp.TopLeftY))),
                         std::min(32767L, static_cast<long>(std::ceil(vp.TopLeftX + vp.Width))),
                         std::min(32767L, static_cast<long>(std::ceil(vp.TopLeftY + vp.Height)))};
    if (scissorOn)
        clip = savedCount ? hudgrab::Pixels{saved[0].left, saved[0].top, saved[0].right, saved[0].bottom} : hudgrab::Pixels{};
    hudgrab::Pixels bands[4];
    const int n = vps ? hudgrab::Outside(clip, hudgrab::InTarget({vp.TopLeftX, vp.TopLeftY, vp.Width, vp.Height}, hole), bands) : 1;
    const bool whole = !vps || (n == 1 && bands[0].left == clip.left && bands[0].top == clip.top && bands[0].right == clip.right &&
                                bands[0].bottom == clip.bottom);
    ID3D11RasterizerState* clipping = whole || scissorOn ? rs : ScissorClone(ctx, rs);
    if (whole || !clipping) {
        // (No state with the scissor test on to be had: drawn whole, the corner shown, rather than nothing.)
        draw();
    } else if (n > 0) {
        if (clipping != rs)
            ctx->RSSetState(clipping);
        for (int i = 0; i < n; ++i) {
            const D3D11_RECT r{bands[i].left, bands[i].top, bands[i].right, bands[i].bottom};
            ctx->RSSetScissorRects(1, &r);
            draw();
        }
        if (clipping != rs)
            ctx->RSSetState(rs);
        ctx->RSSetScissorRects(savedCount, savedCount ? saved : nullptr);
    }
    if (rs)
        rs->Release();
}

// "hudplace": the draw into each eye with the viewport of its own (hudplace.h), kept to that eye; the game's scissor rectangle goes with it. False (nothing
// drawn) when no state with the scissor test on can be had: the caller draws as before.
bool DrawPanel(ID3D11DeviceContext* ctx, const std::function<void()>& draw, const D3D11_VIEWPORT& game, const eyefx::Viewport (&to)[2]) {
    ID3D11RasterizerState* rs = nullptr;
    ctx->RSGetState(&rs);
    bool scissorOn = false;
    if (rs) {
        D3D11_RASTERIZER_DESC d;
        rs->GetDesc(&d);
        scissorOn = d.ScissorEnable != FALSE;
    }
    ID3D11RasterizerState* clipping = scissorOn ? rs : ScissorClone(ctx, rs);
    if (!clipping) {
        if (rs)
            rs->Release();
        return false;
    }
    D3D11_RECT saved[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT savedCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetScissorRects(&savedCount, saved);
    if (clipping != rs)
        ctx->RSSetState(clipping);
    const LONG eye = static_cast<LONG>(game.Height);
    for (LONG e = 0; e < 2; ++e) {
        const eyefx::Rect clip{e * eye, 0, (e + 1) * eye, eye};
        eyefx::Rect r = clip;
        if (scissorOn)
            r = savedCount ? eyefx::Intersect(hudplace::PlaceRect({saved[0].left, saved[0].top, saved[0].right, saved[0].bottom},
                                                                  {game.TopLeftX, game.TopLeftY, game.Width, game.Height}, to[e]),
                                              clip)
                           : eyefx::Rect{0, 0, 0, 0};
        const D3D11_RECT rect{r.left, r.top, r.right, r.bottom};
        const D3D11_VIEWPORT placed{to[e].x, to[e].y, to[e].w, to[e].h, game.MinDepth, game.MaxDepth};
        ctx->RSSetViewports(1, &placed);
        ctx->RSSetScissorRects(1, &rect);
        draw();
    }
    ctx->RSSetViewports(1, &game);
    if (clipping != rs)
        ctx->RSSetState(rs);
    ctx->RSSetScissorRects(savedCount, savedCount ? saved : nullptr);
    if (rs)
        rs->Release();
    return true;
}

// The HUD's place for this frame's draws: each eye's share of the disparity (whole pixels), how far down in both, and the scale. 0, 0 and 1: as before, nothing placed.
struct HudPlace {
    int shift = 0, down = 0;
    float k = 1.0f;
    bool gone = false;  // (a vehicle's, too far aside to be seen)
    eyefx::Moved to;    // a vehicle's place (together mode)
    bool Any() const { return shift != 0 || down != 0 || k != 1.0f || to.kx != 1.0f || to.ky != 1.0f || to.dx != 0.0f || to.dy != 0.0f; }
    eyefx::Moved Whole() const { return {to.kx * k, to.ky * k, to.dx, to.dy}; }  // ... and the scale
    // Each eye's part, by the half of the window it came from (eyefx.h), cut where that half ends once moved.
    eyefx::EyeSplit Split(float eye) const {
        const eyefx::Moved m = Whole();
        eyefx::EyeSplit s = eyefx::SplitForEyes(eye, m.kx, static_cast<float>(shift));
        if (m.dx != 0.0f) {
            const auto end = [&](float dx) { return 0.5f * eye + m.kx * 0.5f * eye + dx + m.dx; };
            s.leftEnd = static_cast<long>(std::clamp(std::ceil(end(s.leftDx)), 0.0f, eye));
            s.rightFrom = static_cast<long>(std::clamp(std::floor(end(s.rightDx)), eye, 2.0f * eye));
            s.copyEnd = static_cast<long>(std::clamp(std::ceil(end(s.copyDx)), eye, 2.0f * eye));
        }
        return s;
    }
};
// Straight ahead in the eyes' off-centre pictures, from their middles, in pixels: how far inward in each, and how far down in both. False: none to go by, or out of reason.
bool Ahead(float eyePixels, int& inward, int& down) {
    float right[2] = {}, up[2] = {};
    if (!views::OffCentre(0, right[0], up[0]) || !views::OffCentre(1, right[1], up[1]))
        return false;
    const int in = static_cast<int>(std::lround(0.5f * (right[1] - right[0]) * eyePixels)), half = static_cast<int>(eyePixels) / 2;
    if (in <= -half || in >= half)
        return false;
    inward = in;
    down = static_cast<int>(std::lround(0.5f * (up[0] + up[1]) * eyePixels));
    if (std::abs(down) >= half)
        down = 0;
    return true;
}
HudPlace HudPlaceFor(float eyePixels, bool window = false) {
    HudPlace h;
    h.k = eyefx::HudScale(g_hudScale.load(std::memory_order_relaxed));
    if (float x = 0.0f, y = 0.0f; window && togetherpolicy::Current() == togetherpolicy::Mode::kTogether && g_hudSeat.load(std::memory_order_relaxed)) {
        const int ahead = camera::DrawnAhead(x, y);
        h.gone = ahead == 2;
        // Said as it changes: not in a vehicle, ahead, or too far aside to be seen.
        static std::atomic<int> s_ahead{0};
        if (s_ahead.exchange(ahead, std::memory_order_relaxed) != ahead)
            Log("Overlay: a vehicle's HUD: %s", ahead == 0 ? "no vehicle" : ahead == 1 ? "stands where the vehicle points" : "too far aside, not drawn");
        if (ahead == 1)
            h.to = eyefx::MoveAhead(x, y, eyePixels, views::RenderedFov());
    }
    const float depth = jethud::HudDepth(g_hudDepth.load(std::memory_order_relaxed));  // (in the jet's back seat the helmet display's)
    if (depth > 0.0f) {
        const float ipd = views::EyeOffset(1) - views::EyeOffset(0);
        const float fov = views::RenderedFov();
        static std::atomic<int> s_kept{-1};  // (the render thread's: held against an eye distance read a hair either way: eyefx.h)
        h.shift = eyefx::HudShiftKept(eyefx::HudDisparity(ipd, eyePixels, fov, depth), s_kept.load(std::memory_order_relaxed));
        s_kept.store(h.shift, std::memory_order_relaxed);
        // Said whenever what it comes to changes (an eye distance or an angle the headset gives: not every frame).
        static std::atomic<int> s_said{-1};
        static std::atomic<uint32_t> s_saidSize{0};
        const uint32_t size = static_cast<uint32_t>(eyePixels);
        if (s_said.exchange(h.shift, std::memory_order_relaxed) != h.shift || s_saidSize.exchange(size, std::memory_order_relaxed) != size)
            Log("Overlay: the HUD at %.2f m: each eye's copy moved %d px toward the other (eyes %.1f mm apart, the picture %u px over %.2f degrees)%s", depth,
                h.shift, ipd * 1000.0f, size, fov * 57.2957795f, h.shift ? "" : ": nothing to move (no eye distance or angle yet)");
    }
    // Each eye's picture drawn off-centre (views.cpp: a Pimax, or weapon.txt offcentre): straight ahead is that share of the picture inward of its middle, and
    // the HUD's middle goes there too, the left eye's moved right and the right eye's copy left, as the depth's share is (else each eye's HUD sits that far
    // outward of straight ahead, the two never one). And up or down with it, alike in both (a lens that sees further down than up: lensfitrun.h).
    if (int inward = 0, down = 0; Ahead(eyePixels, inward, down)) {
        h.shift += inward;
        h.down = down;
        static std::atomic<int> s_said{0};
        const int now = 1 + inward + 10000 * down;
        if (s_said.exchange(now, std::memory_order_relaxed) != now)
            Log("Overlay: the HUD's middle put where straight ahead is in each eye's off-centre picture: %d px inward and %d px up (of %.0f)", inward, -down, eyePixels);
    }
    return h;
}
// The place of what lies over an eye's whole picture (eyefx.h CoverScale): about straight ahead, and over every corner still. Nothing while the pictures are centred.
HudPlace CoverPlaceFor(float eyePixels) {
    HudPlace c;
    if (!lensfitrun::WholeAhead() || !Ahead(eyePixels, c.shift, c.down) || (c.shift == 0 && c.down == 0))
        return {};
    c.k = eyefx::CoverScale(eyePixels, static_cast<float>(c.shift), static_cast<float>(c.down));
    return c;
}
void SayCover(uint64_t sum, uint32_t count, const HudPlace& c, float eyePixels) {
    static std::atomic<uint64_t> s_said[8] = {};
    for (auto& said : s_said) {
        uint64_t none = 0;
        if (said.load(std::memory_order_relaxed) == sum)
            return;
        if (said.compare_exchange_strong(none, sum)) {
            Log("Overlay: what lies over the whole picture (PS %016llx, %u vertices) laid about straight ahead in each eye: %d px inward, %d px up, %.3f as big (of %.0f px)",
                static_cast<unsigned long long>(sum), count, c.shift, -c.down, c.k, eyePixels);
            return;
        }
    }
}

// Draws into the window's right half what the draw puts at its left edge: that half into the half
// picture, the draw there (blending onto it as onto the window), and back. Things that read the
// scene by where on the window they are read it right only at the left edge. False when it can't
// (a depth or stencil test wants the window's own depth). place: the HUD's place in the right eye
// (moved left by its shift, scaled), or none.
bool IntoRightHalf(ID3D11DeviceContext* ctx, const std::function<void()>& draw, const HudPlace* place = nullptr,
                   const D3D11_VIEWPORT* viewport = nullptr) {
    ID3D11DepthStencilState* depthState = nullptr;
    UINT ref = 0;
    ctx->OMGetDepthStencilState(&depthState, &ref);
    bool needsDepth = false;
    if (depthState) {
        D3D11_DEPTH_STENCIL_DESC d;
        depthState->GetDesc(&d);
        needsDepth = d.DepthEnable || d.StencilEnable;
        depthState->Release();
    }
    ID3D11RenderTargetView* target = nullptr;
    ID3D11DepthStencilView* depth = nullptr;
    ctx->OMGetRenderTargets(1, &target, &depth);
    ID3D11Resource* window = nullptr;
    ID3D11Texture2D* windowTexture = nullptr;
    ID3D11Device* device = nullptr;
    bool done = false;
    if (target && !(needsDepth && depth)) {
        target->GetResource(&window);
        if (window && SUCCEEDED(window->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&windowTexture)))) {
            D3D11_TEXTURE2D_DESC desc;
            windowTexture->GetDesc(&desc);
            ctx->GetDevice(&device);
            if (device && desc.SampleDesc.Count == 1 && desc.Width == 2 * desc.Height && HalfTarget(device, desc)) {
                const UINT half = desc.Width / 2;
                const D3D11_BOX right{half, 0, 0, desc.Width, desc.Height, 1};
                ctx->CopySubresourceRegion(g_half, 0, 0, 0, 0, windowTexture, 0, &right);
                ctx->OMSetRenderTargets(1, &g_halfView, nullptr);
                const float eye = static_cast<float>(desc.Height);
                // Placed: the left half's copy (the half picture is the right eye's, at the window's left edge), cut where that half ends (eyefx.h).
                const eyefx::EyeSplit split = place ? place->Split(eye) : eyefx::EyeSplit{};
                if (!place || !viewport || !place->Any() ||
                    !DrawPlaced(ctx, draw, *viewport, eye, place->Whole(), split.copyDx - eye, static_cast<float>(place->down), 0,
                                static_cast<LONG>(split.copyEnd - static_cast<long>(half))))
                    draw();
                ctx->OMSetRenderTargets(1, &target, depth);
                const D3D11_BOX back{0, 0, 0, half, desc.Height, 1};
                ctx->CopySubresourceRegion(windowTexture, 0, half, 0, 0, g_half, 0, &back);
                done = true;
            }
        }
    }
    if (device)
        device->Release();
    if (windowTexture)
        windowTexture->Release();
    if (window)
        window->Release();
    if (depth)
        depth->Release();
    if (target)
        target->Release();
    static std::atomic<bool> s_told{false};
    if (!done && !s_told.exchange(true))
        Log("Overlay: something for the right eye couldn't be drawn into its half (%s)",
            needsDepth ? "it tests depth or stencil" : "no window picture");
    return done;
}

// The draw again a half to the right (viewport and scissor), as a copy for the right eye.
void DrawMovedRight(ID3D11DeviceContext* ctx, const std::function<void()>& draw, const D3D11_VIEWPORT& viewport) {
    const float half = viewport.Height;  // an eye is as wide as the window is high
    D3D11_VIEWPORT moved = viewport;
    moved.TopLeftX += half;
    D3D11_RECT scissor[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE], shifted[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    UINT scissors = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetScissorRects(&scissors, scissor);
    for (UINT i = 0; i < scissors; ++i) {
        shifted[i] = scissor[i];
        shifted[i].left += static_cast<LONG>(half);
        shifted[i].right += static_cast<LONG>(half);
    }
    ctx->RSSetViewports(1, &moved);
    if (scissors)
        ctx->RSSetScissorRects(scissors, shifted);
    draw();
    ctx->RSSetViewports(1, &viewport);
    if (scissors)
        ctx->RSSetScissorRects(scissors, scissor);
}

// ---- "hudeye": the HUD in the eye's square ----
// The HUD's time: both views' own pictures are on the window (g_viewPictures), and Present hasn't come. What's drawn onto the window by indices then is the
// HUD or the pause menu: all 655 of their draws in the frames logged were, and the views' pictures, their own passes, a film and the orange markers' key
// never (Draw, 2026-10-31 to 2026-12-16).
// The main menu too, on purpose, when it's reached from a mission: the VR view stays on after EXIT TO MENU, so the menu is drawn over two views' pictures as a
// pause menu is, and lay over the seam as it did (2026-11-18 21:19: its list at the left eye's right end and again at the right eye's, the mission's picture
// cut in two by the seam; the owner has picked his next mission there in the headset). As the game starts the view is still flat and nothing comes here.
// Not told apart by the player's soldier, as the film on the headset's screen is (xr_runtime.cpp, FilmStep): there is none for the 5 s after a death either,
// with the whole HUD still drawn (37 times in the logs of 2026-11-18 to 12-16), and it would jump back over the seam at each one. (That menu hasn't been
// filmed with the word on: were its two pictures drawn from anything but an eye square or half of one, it would stay as it was, and NoteLeft says so.)
bool HudTime() {
    return HudEye() > 0 && g_eyePictures.load(std::memory_order_relaxed) == 2 &&
           g_viewPictures.load(std::memory_order_relaxed) == 2;
}

// The window's viewport and the scissor rectangles on the context laid into the left eye's square (eyefx.h InEyeSquare) while this lives, for both eyes' draws
// to be made from (the right eye's a half to the right of it, as ever), and the game's own back after: it keeps in mind what it set last and leaves out
// setting it again. Nothing is done with lay false.
class LaidInEye {
public:
    LaidInEye(ID3D11DeviceContext* ctx, const D3D11_VIEWPORT& game, bool lay) : m_ctx(lay ? ctx : nullptr), m_game(game), m_at(game) {
        if (!lay)
            return;
        const eyefx::Viewport v = eyefx::InEyeSquare(eyefx::Viewport{game.TopLeftX, game.TopLeftY, game.Width, game.Height});
        m_at = {v.x, v.y, v.w, v.h, game.MinDepth, game.MaxDepth};
        ctx->RSSetViewports(1, &m_at);
        m_rects = kMost;
        ctx->RSGetScissorRects(&m_rects, m_rect);
        if (!m_rects)
            return;
        D3D11_RECT laid[kMost];
        for (UINT i = 0; i < m_rects; ++i) {
            const eyefx::Rect r = eyefx::InEyeSquare(eyefx::Rect{m_rect[i].left, m_rect[i].top, m_rect[i].right, m_rect[i].bottom});
            laid[i] = {r.left, r.top, r.right, r.bottom};
        }
        ctx->RSSetScissorRects(m_rects, laid);
    }
    ~LaidInEye() {
        if (!m_ctx)
            return;
        m_ctx->RSSetViewports(1, &m_game);
        if (m_rects)
            m_ctx->RSSetScissorRects(m_rects, m_rect);
    }
    LaidInEye(const LaidInEye&) = delete;
    LaidInEye& operator=(const LaidInEye&) = delete;
    // The viewport the draw goes out with: the laid one, or the game's own.
    const D3D11_VIEWPORT& At() const { return m_at; }

private:
    static constexpr UINT kMost = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ID3D11DeviceContext* m_ctx;
    D3D11_VIEWPORT m_game, m_at;
    UINT m_rects = 0;
    D3D11_RECT m_rect[kMost];
};

// What "hudeye" leaves as it was, each said once a run: none of them seen in any frame logged, so a log without these lines says the whole HUD was laid.
enum class Left { kViewport, kNoIndices, kNotBothViews };
void NoteLeft(Left what, ID3D11DeviceContext* ctx, UINT count, const D3D11_VIEWPORT& v) {
    static std::atomic<uint32_t> s_said{0};
    const uint32_t bit = 1u << static_cast<int>(what);
    if ((s_said.load(std::memory_order_relaxed) & bit) || !OntoWindow(ctx) || (s_said.fetch_or(bit, std::memory_order_relaxed) & bit))
        return;
    if (what == Left::kNotBothViews)
        Log("Overlay: two pictures went onto the window in a frame, %d of them an eye's own: what came after them left as before (hudeye)",
            g_viewPictures.load(std::memory_order_relaxed));
    else
        Log("Overlay: a draw after both eyes' pictures (%u, viewport %.0f %.0f, %.0f x %.0f, PS %016llx) %s: left as before (hudeye)", count, v.TopLeftX, v.TopLeftY,
            v.Width, v.Height, static_cast<unsigned long long>(shaders::ChecksumOf(PixelShader(ctx))),
            what == Left::kViewport ? "came with a viewport of its own" : "came with the window's viewport and no indices, so it isn't the HUD's");
}

// ---- "fxhold": an effect only the first view draws, held for the right eye ----
// Everything a screen effect's draw is made of, each piece held (Get*), to draw it again later as it was. Shaders past the vertex and pixel shaders aren't
// a screen effect's: a draw with any is never held.
struct PipelineState {
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    static constexpr int kStreams = 4, kBuffers = 4, kViews = 8, kSamplers = 4;
    ID3D11Buffer* vb[kStreams] = {};
    UINT stride[kStreams] = {}, offset[kStreams] = {};
    ID3D11Buffer* ib = nullptr;
    DXGI_FORMAT ibFormat = DXGI_FORMAT_UNKNOWN;
    UINT ibOffset = 0;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    ID3D11Buffer* vsCb[kBuffers] = {};
    UINT vsFirst[kBuffers] = {}, vsNum[kBuffers] = {};
    ID3D11Buffer* psCb[kBuffers] = {};
    UINT psFirst[kBuffers] = {}, psNum[kBuffers] = {};
    ID3D11ShaderResourceView* srv[kViews] = {};
    ID3D11SamplerState* samplers[kSamplers] = {};
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT sampleMask = 0xFFFFFFFF;
    ID3D11DepthStencilState* depth = nullptr;
    UINT ref = 0;
    ID3D11RasterizerState* rs = nullptr;
    UINT viewports = 0;
    D3D11_VIEWPORT viewport[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT scissors = 0;
    D3D11_RECT scissor[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;

    void Capture(ID3D11DeviceContext* ctx) {
        ctx->IAGetInputLayout(&layout);
        ctx->IAGetPrimitiveTopology(&topology);
        ctx->IAGetVertexBuffers(0, kStreams, vb, stride, offset);
        ctx->IAGetIndexBuffer(&ib, &ibFormat, &ibOffset);
        ctx->VSGetShader(&vs, nullptr, nullptr);
        ctx->PSGetShader(&ps, nullptr, nullptr);
        ctx->GSGetShader(&gs, nullptr, nullptr);
        ctx->HSGetShader(&hs, nullptr, nullptr);
        ctx->DSGetShader(&ds, nullptr, nullptr);
        ID3D11DeviceContext1* ctx1 = nullptr;
        if (SUCCEEDED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))) && ctx1) {
            ctx1->VSGetConstantBuffers1(0, kBuffers, vsCb, vsFirst, vsNum);
            ctx1->PSGetConstantBuffers1(0, kBuffers, psCb, psFirst, psNum);
            ctx1->Release();
        } else {
            ctx->VSGetConstantBuffers(0, kBuffers, vsCb);
            ctx->PSGetConstantBuffers(0, kBuffers, psCb);
        }
        ctx->PSGetShaderResources(0, kViews, srv);
        ctx->PSGetSamplers(0, kSamplers, samplers);
        ctx->OMGetBlendState(&blend, factor, &sampleMask);
        ctx->OMGetDepthStencilState(&depth, &ref);
        ctx->RSGetState(&rs);
        viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        ctx->RSGetViewports(&viewports, viewport);
        scissors = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        ctx->RSGetScissorRects(&scissors, scissor);
        ctx->OMGetRenderTargets(1, &rtv, &dsv);
    }

    // A constant buffer bound back as it was: whole unless a part of it was (D3D11.1's ranges).
    static void SetBuffers(ID3D11DeviceContext* ctx, ID3D11DeviceContext1* ctx1, bool pixel, ID3D11Buffer* const* b, const UINT* first, const UINT* num) {
        for (UINT i = 0; i < kBuffers; ++i) {
            bool part = false;
            if (ctx1 && b[i]) {
                D3D11_BUFFER_DESC d;
                b[i]->GetDesc(&d);
                part = first[i] != 0 || (num[i] != 0 && num[i] * 16 < d.ByteWidth);
            }
            if (part)
                pixel ? ctx1->PSSetConstantBuffers1(i, 1, &b[i], &first[i], &num[i]) : ctx1->VSSetConstantBuffers1(i, 1, &b[i], &first[i], &num[i]);
            else
                pixel ? ctx->PSSetConstantBuffers(i, 1, &b[i]) : ctx->VSSetConstantBuffers(i, 1, &b[i]);
        }
    }

    void Apply(ID3D11DeviceContext* ctx) const {
        ctx->IASetInputLayout(layout);
        ctx->IASetPrimitiveTopology(topology);
        ctx->IASetVertexBuffers(0, kStreams, vb, stride, offset);
        ctx->IASetIndexBuffer(ib, ibFormat, ibOffset);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        ctx->GSSetShader(gs, nullptr, 0);
        ctx->HSSetShader(hs, nullptr, 0);
        ctx->DSSetShader(ds, nullptr, 0);
        ID3D11DeviceContext1* ctx1 = nullptr;
        if (FAILED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))))
            ctx1 = nullptr;
        SetBuffers(ctx, ctx1, false, vsCb, vsFirst, vsNum);
        SetBuffers(ctx, ctx1, true, psCb, psFirst, psNum);
        if (ctx1)
            ctx1->Release();
        ctx->PSSetShaderResources(0, kViews, srv);
        ctx->PSSetSamplers(0, kSamplers, samplers);
        ctx->OMSetBlendState(blend, factor, sampleMask);
        ctx->OMSetDepthStencilState(depth, ref);
        ctx->RSSetState(rs);
        ctx->RSSetViewports(viewports, viewports ? viewport : nullptr);
        ctx->RSSetScissorRects(scissors, scissors ? scissor : nullptr);
        ctx->OMSetRenderTargets(1, &rtv, dsv);
    }

    template <class T> static void Let(T*& p) {
        if (p)
            p->Release();
        p = nullptr;
    }
    void Release() {
        Let(layout);
        for (auto& b : vb)
            Let(b);
        Let(ib);
        Let(vs);
        Let(ps);
        Let(gs);
        Let(hs);
        Let(ds);
        for (auto& b : vsCb)
            Let(b);
        for (auto& b : psCb)
            Let(b);
        for (auto& v : srv)
            Let(v);
        for (auto& s : samplers)
            Let(s);
        Let(blend);
        Let(depth);
        Let(rs);
        Let(rtv);
        Let(dsv);
    }
};

// A held draw: its pieces, its buffers' contents as they were at that moment (copied on the card: the game fills its buffers again for the next draws,
// and nothing is read back), and how it was drawn.
struct HeldDraw {
    PipelineState state;
    bool indexed = false;
    UINT count = 0, start = 0;
    INT base = 0;
    ID3D11PixelShader* psKey = nullptr;  // (for the second view's like it: never drawn again then)
    uint64_t sum = 0;
};
constexpr int kMostHeld = 4;
HeldDraw g_held[kMostHeld];
int g_heldCount = 0;  // this frame's; under g_shadersMutex
// The copies' own buffers, kept from frame to frame: [held][piece] (4 streams, the index buffer, 4 vertex and 4 pixel constant buffers).
constexpr int kCopyPieces = PipelineState::kStreams + 1 + 2 * PipelineState::kBuffers;
ID3D11Buffer* g_heldCopies[kMostHeld][kCopyPieces] = {};

// The buffer's contents now into the slot's own copy, which takes its place in the held state; false if it can't be made.
bool CopyInto(ID3D11DeviceContext* ctx, ID3D11Buffer*& held, ID3D11Buffer*& own) {
    if (!held)
        return true;
    D3D11_BUFFER_DESC d;
    held->GetDesc(&d);
    if (d.MiscFlags != 0)
        return false;  // (a structured or indirect buffer: not a screen effect's)
    D3D11_BUFFER_DESC o{};
    if (own)
        own->GetDesc(&o);
    if (!own || o.ByteWidth != d.ByteWidth || o.BindFlags != d.BindFlags) {
        if (own)
            own->Release(), own = nullptr;
        D3D11_BUFFER_DESC n{};
        n.ByteWidth = d.ByteWidth;
        n.Usage = D3D11_USAGE_DEFAULT;
        n.BindFlags = d.BindFlags;
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        if (device) {
            device->CreateBuffer(&n, nullptr, &own);
            device->Release();
        }
        if (!own)
            return false;
    }
    ctx->CopyResource(own, held);
    held->Release();
    held = own;
    own->AddRef();
    return true;
}

// Takes the draw as it is now for the right eye. False: it can't be held (it tests depth or stencil, has shaders past the pixel shader, or a buffer that
// can't be copied); the caller does as before.
bool Hold(ID3D11DeviceContext* ctx, bool indexed, UINT count, UINT start, INT base, uint64_t sum) {
    if (g_heldCount >= kMostHeld)
        return false;
    HeldDraw& h = g_held[g_heldCount];
    h.state.Release();
    h.state.Capture(ctx);
    bool ok = !h.state.gs && !h.state.hs && !h.state.ds;
    if (ok && h.state.depth && h.state.dsv) {
        D3D11_DEPTH_STENCIL_DESC d;
        h.state.depth->GetDesc(&d);
        ok = !d.DepthEnable && !d.StencilEnable;
    }
    ID3D11Buffer** own = g_heldCopies[g_heldCount];
    int piece = 0;
    for (int i = 0; ok && i < PipelineState::kStreams; ++i)
        ok = CopyInto(ctx, h.state.vb[i], own[piece++]);
    if (ok)
        ok = CopyInto(ctx, h.state.ib, own[piece++]);
    for (int i = 0; ok && i < PipelineState::kBuffers; ++i)
        ok = CopyInto(ctx, h.state.vsCb[i], own[piece++]) && CopyInto(ctx, h.state.psCb[i], own[piece++]);
    if (!ok) {
        h.state.Release();
        return false;
    }
    PipelineState::Let(h.state.dsv);  // drawn again with no depth view: it tests neither
    h.indexed = indexed, h.count = count, h.start = start, h.base = base;
    h.psKey = h.state.ps;
    h.sum = sum;
    ++g_heldCount;
    return true;
}

// The held draws again, a half to the right, onto the window as it is now (the right eye's picture just gone into its half): through the context as the
// game draws, the mod's hooks letting them pass.
void Reissue(ID3D11DeviceContext* ctx) {
    std::lock_guard lock(g_shadersMutex);
    if (!g_heldCount)
        return;
    PipelineState now;
    now.Capture(ctx);
    for (int i = 0; i < g_heldCount; ++i) {
        PipelineState placed = g_held[i].state;  // (no references of its own: applied, never released)
        placed.rtv = now.rtv;
        placed.dsv = nullptr;
        for (UINT v = 0; v < placed.viewports; ++v)
            placed.viewport[v].TopLeftX += placed.viewport[v].Height;  // an eye is as wide as the window is high
        for (UINT s = 0; s < placed.scissors; ++s) {
            const LONG half = static_cast<LONG>(placed.viewport[0].Height);
            placed.scissor[s].left += half;
            placed.scissor[s].right += half;
        }
        placed.Apply(ctx);
        t_reissuing = true;
        const auto again = [&] {
            if (g_held[i].indexed)
                ctx->DrawIndexed(g_held[i].count, g_held[i].start, g_held[i].base);
            else
                ctx->Draw(g_held[i].count, g_held[i].start);
        };
        // (Over the right eye's picture about straight ahead, as the left eye's was laid: CoverPlaceFor. Its viewport stands an eye to the right already.)
        const float eye = placed.viewports ? placed.viewport[0].Height : 0.0f;
        const HudPlace cover = eye > 0.0f ? CoverPlaceFor(eye) : HudPlace{};
        bool laid = false;
        if (cover.Any()) {
            const lensround::Bigger finer(cover.k);
            const eyefx::EyeSplit split = eyefx::SplitForEyes(eye, cover.k, static_cast<float>(cover.shift));
            D3D11_VIEWPORT left = placed.viewport[0];
            left.TopLeftX -= eye;
            if (placed.scissors) {
                D3D11_RECT cut = placed.scissor[0];
                cut.left -= static_cast<LONG>(eye), cut.right -= static_cast<LONG>(eye);
                ctx->RSSetScissorRects(1, &cut);
            }
            laid = DrawPlaced(ctx, again, left, eye, cover.Whole(), split.copyDx, static_cast<float>(cover.down), static_cast<LONG>(eye), split.copyEnd);
            if (!laid)
                placed.Apply(ctx);
        }
        if (!laid)
            again();
        t_reissuing = false;
        CensusAdd(g_held[i].sum, kHeldKind, g_held[i].count);
    }
    now.Apply(ctx);
    now.Release();
}

void ReleaseHeld() {
    for (int i = 0; i < g_heldCount; ++i)
        g_held[i].state.Release();
    g_heldCount = 0;
}

// A depth of field composite's first sight, by checksum, phase, viewport (eye or window) and, for the second view's, whether the first view drew its twin
// this frame: said once each.
std::atomic<uint32_t> g_dofSeen{0};
void NoteDof(uint64_t sum, int phase, bool window, bool routed, bool twin = true) {
    const uint32_t bit = 1u << ((sum == eyefx::kDofByDistance ? 0 : 8) + (phase == 1 ? 0 : 4) + (window ? 2 : 0) + (twin ? 0 : 1));
    if (g_dofSeen.fetch_or(bit, std::memory_order_relaxed) & bit)
        return;
    Log("Overlay: %s (%016llx) drawn by the %s view with %s viewport: %s", sum == eyefx::kDofByDistance ? "the depth of field by distance" : "the suppression blur's clear middle",
        static_cast<unsigned long long>(sum), phase == 1 ? "first" : "second", window ? "the window's" : "an eye's",
        !routed      ? (window ? "routed by its viewport (dofroute 0): as drawn" : "routed by its viewport (dofroute 0): as an eye effect")
        : phase == 1 ? "drawn into the left eye as the game draws it (its own)"
        : twin       ? "drawn into the right half only (its own)"
        : window     ? "the first view drew none this frame: into the right half, as before 2026-11-25"
                     : "the first view drew none this frame: into both eyes, as before 2026-11-25");
}

}

namespace overlay {

void FinishFrame(IDXGISwapChain* swap) {
    t_reissuing = true;  // (from here to NewFrame every draw on this thread is the mod's own, these and what it lays over the HUD at the Present: left as it is, not counted
                         // for an eye's picture, not copied into the right eye as a piece of the HUD)
    jethud::Layer layer;
    const bool lay = jethud::TakeLayer(layer);  // (the jet's back seat alone; asked every frame, it is this one's)
    if (!g_keyTarget)
        return;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    g_keyTarget->GetDevice(&device);
    if (device)
        device->GetImmediateContext(&ctx);
    if (ctx) {
        const HudPlace place = lay ? HudPlaceFor(static_cast<float>(g_key.height)) : HudPlace{};
        TakeOffOrange(ctx, swap, lay ? &layer : nullptr, place.k, place.shift, place.down);
    } else {
        Drop(g_keyTarget), Drop(g_keyTexture);
    }
    Drop(ctx);
    Drop(device);
}

void BeforeResize() {
    const bool key = g_keyTarget != nullptr;
    Drop(g_keyTarget), Drop(g_keyTexture);  // (the HUD begun this frame keeps its orange once)
    int held = 0;
    {
        std::lock_guard lock(g_shadersMutex);
        held = g_heldCount;
        ReleaseHeld();
    }
    static int s_said = 0;
    if ((key || held) && s_said < 4) {
        ++s_said;
        Log("Overlay: the game's picture gets another size in the middle of a frame: what was kept of the old one let go (%s%s%d effects held for the right eye)", key ? "the HUD's" : "",
            key ? ", " : "", held);
    }
}

void SetKeepOrange(bool keep) {
    if (g_keepOrange.exchange(keep) != keep)
        Log("Overlay: the enemies' orange markers %s", keep ? "shown (orangemarkers 1)" : "taken off");
}

void SetKeepCrosshair(bool keep) {
    if (g_keepCrosshair.exchange(keep) != keep)
        Log("Overlay: the game's crosshair %s", keep ? "shown (crosshair 1)" : "taken off");
}

void SetKeepHitMarkers(bool keep) {
    if (g_keepHitMarkers.exchange(keep) != keep)
        Log("Overlay: the game's hit indicator %s", keep ? "shown (hitmarkers 1)" : "left out of the HUD");
}

void SetKeepDamageArcs(bool keep) {
    if (g_keepDamageArcs.exchange(keep) != keep)
        Log("Overlay: the game's damage indicator (the red arcs where a hit came from) %s", keep ? "shown" : "left out of the HUD");
}

namespace {

// The first view's effects that went without a match this frame (and those held, unless the second view drew theirs after all): their streaks go on, all
// others' end. Under g_shadersMutex.
void UpdateStreaks() {
    uint64_t alone[16];
    int count = 0;
    const auto matched = [](uint64_t sum) { return std::find(g_matchedSums.begin(), g_matchedSums.end(), sum) != g_matchedSums.end(); };
    const auto add = [&](uint64_t sum) {
        if (!sum || matched(sum) || count >= 16 || std::find(alone, alone + count, sum) != alone + count)
            return;
        alone[count++] = sum;
    };
    for (const EyeEffect& e : g_eyeEffects)
        add(e.sum);
    for (int i = 0; i < g_heldCount; ++i)
        add(g_held[i].sum);
    for (Streak& s : g_streaks)
        if (std::find(alone, alone + count, s.sum) == alone + count)
            s.frames = 0;
    for (int i = 0; i < count; ++i) {
        auto it = std::find_if(g_streaks.begin(), g_streaks.end(), [&](const Streak& s) { return s.sum == alone[i]; });
        if (it != g_streaks.end())
            ++it->frames;
        else if (g_streaks.size() < 32)
            g_streaks.push_back({alone[i], 1});
    }
}

// Once a second: what the census found since, each row at most once a minute. Under g_shadersMutex.
void CensusLine(ULONGLONG now) {
    char line[1600];
    int used = 0;
    for (int kind = 0; kind < kCensusKinds; ++kind) {
        bool first = true;
        for (CensusRow& r : g_censusRows) {
            if (r.kind != kind || !r.count || (r.logged && now - r.logged < 60000))
                continue;
            if (used < static_cast<int>(sizeof(line)) - 320)  // (room for a kind's name and a row: snprintf never past the end)
                used += std::snprintf(line + used, sizeof(line) - used, "%s%s: PS %016llx (%u vertices) x%u", first ? (used ? "; " : "") : ", ",
                                      first ? kCensusNames[kind] : "", static_cast<unsigned long long>(r.sum), r.vertices, r.count);
            first = false;
            r.logged = now;
        }
    }
    for (CensusRow& r : g_censusRows)
        r.count = 0;
    if (used)
        Log("Overlay: screen effects in the last second: %s", line);
}

bool g_bagWaits = false;  // the bag's dark over the right half is to be laid yet (the drawing thread's alone)
// ... now, if the second view has drawn all of its own passes; last: what's drawn next is none of them, so whatever it left out.
void LayBagRest(ID3D11DeviceContext* ctx, bool last) {
    if (!g_bagWaits)
        return;
    if (!last) {
        std::lock_guard lock(g_shadersMutex);
        if (!g_ownPasses.empty())
            return;
    }
    g_bagWaits = false;
    t_reissuing = true;
    scenebagrun::Lay(ctx, 2);
    t_reissuing = false;
}

}  // namespace

void NewFrame() {
    t_reissuing = false;
    g_lastFramePictures.store(g_eyePictures.exchange(0, std::memory_order_relaxed), std::memory_order_relaxed);
    g_viewPictures.store(0, std::memory_order_relaxed);
    g_blurredPictures.store(0, std::memory_order_relaxed);
    g_lastFrameBlurred.store(g_blurSeen.exchange(0, std::memory_order_relaxed) == 2, std::memory_order_relaxed);
    g_hudIndex.store(0, std::memory_order_relaxed);
    g_frameNumber.fetch_add(1, std::memory_order_relaxed);
    if (std::exchange(g_bagWaits, false))
        scenebagrun::Missed();  // (neither the second view's own pass nor a piece of the HUD came after its picture)
    hudplace::NewFrame();
    static ULONGLONG lastLog = 0;
    const ULONGLONG now = GetTickCount64();
    const bool second = now - lastLog >= 1000;
    if (second) {
        lastLog = now;
        const uint32_t laid = g_hudLaid.exchange(0);
        const int hudEye = HudEye();
        if (const uint32_t draws = g_hudDraws.exchange(0), copies = g_hudCopies.exchange(0); (draws || copies) && hudEye > 0)
            Log("Overlay: last second %u HUD draws in the left eye, %u copied into the right; %u came with the window's viewport, laid into the eyes' squares (hudeye %d)",
                draws, copies, laid, hudEye);
        else if (draws || copies)
            Log("Overlay: last second %u HUD draws in the left eye, %u copied into the right", draws, copies);
        if (const uint32_t out = g_hitMarksOut.exchange(0))
            Log("Overlay: last second %u draws of the game's hit indicator left out (weapon.txt hitmarkers 1 keeps them)", out);
    }
    if (int asked = 1; !g_logFrame.compare_exchange_strong(asked, 2))
        g_logFrame.store(0);
    std::lock_guard lock(g_shadersMutex);
    for (const EyeEffect& e : g_eyeEffects)
        CensusAdd(e.sum, kAlone, e.count);
    for (const EyeEffect& e : g_ownPasses)  // (what the second view didn't match: a depth of field composite only the first view drew)
        if (eyefx::IsDofComposite(e.sum))
            CensusAdd(e.sum, kDofFirstAlone, e.count);
    UpdateStreaks();
    if (second)
        CensusLine(now);
    g_eyeEffects.clear();
    g_ownPasses.clear();
    g_matchedSums.clear();
    ReleaseHeld();
}

bool PictureBlurred() {
    return g_blurredPictures.load(std::memory_order_relaxed) >= 2;
}

int EyePicturesSoFar() {
    return g_eyePictures.load(std::memory_order_relaxed);
}

int LastFramePictures() {
    return g_lastFramePictures.load(std::memory_order_relaxed);
}

bool HudInEyes() {
    return HudEye() > 0 && views::RightEyeAtLeft() && LastFramePictures() >= 2;
}

bool LastFrameBlurred() {
    return g_lastFrameBlurred.load(std::memory_order_relaxed);
}

void WatchBlur(bool on) {
    g_watchBlur.store(on, std::memory_order_relaxed);
}

void SetFilm(bool on) {
    g_film.store(on, std::memory_order_relaxed);
}

// (Worked out again at either's change: the player's switch is read with weapon.txt, the server's share comes over the bridge at any time.)
static void BlurShareNow() {
    const float share = !g_blurOn.load(std::memory_order_relaxed)       ? 0.0f
                        : g_blurByServer.load(std::memory_order_relaxed) ? g_serverBlur.load(std::memory_order_relaxed)
                                                                         : 1.0f;
    if (g_blurShare.exchange(share) != share)
        Log("Overlay: the suppression blur drawn at %.0f%%", share * 100.0f);
}

void SetSuppressionBlur(bool on, bool server) {
    g_blurOn.store(on, std::memory_order_relaxed);
    g_blurByServer.store(server, std::memory_order_relaxed);
    BlurShareNow();
}

void SetServerBlur(float share) {
    if (!(share >= 0.0f && share <= 1.0f))
        return;
    g_serverBlur.store(share, std::memory_order_relaxed);
    BlurShareNow();
}

void SetSoldier(bool there) {
    g_soldier.store(there, std::memory_order_relaxed);
}

void SetDofRoute(bool on) {
    if (g_dofRoute.exchange(on) != on)
        Log("Overlay: the depth of field's composites %s", on ? "each drawn over its own view's eye, whatever their viewport (dofroute 1)"
                                                              : "routed by their viewport alone, as before 2026-11-25 (dofroute 0)");
}

void SetCensus(bool on) {
    if (g_census.exchange(on) != on)
        Log("Overlay: the screen effects' census %s", on ? "on (fxcensus 1)" : "off (fxcensus 0)");
}

void SetReaders(bool on) {
    if (g_readers.exchange(on) != on)
        Log("Overlay: an effect with an eye's viewport reading its view's picture %s", on ? "drawn as that view's own pass: the left eye's between the pictures, the right half only after (fxreaders 1)"
                                                                                        : "routed as before (fxreaders 0)");
}

void SetHold(bool on) {
    if (g_hold.exchange(on) != on)
        Log("Overlay: an effect only the first view draws %s", on ? "held for the right eye after three frames without a match (fxhold 1)" : "left out, as before (fxhold 0)");
}

// ("huddepth" and "hudscale" reach what "hudplace" leaves alone: its own pieces have a size and a distance each.)
constexpr char kHudWordsReach[] = "with hudplace on only of what it leaves where it was: hudpanel and hudmarkers have its pieces'";
void SetHudDepth(float metres) {
    const float kept = std::isfinite(metres) && metres > 0.0f ? std::clamp(metres, eyefx::kNearestHud, eyefx::kFarthestHud) : 0.0f;
    if (g_hudDepth.exchange(kept) != kept)
        Log("Overlay: the HUD %s; %s", kept > 0.0f ? "given a depth (huddepth): its place said with its first draw" : "at infinity, the same pixels in both eyes (huddepth 0)", kHudWordsReach);
}

void SetHudSeat(bool on) {
    if (g_hudSeat.exchange(on) != on)
        Log("Overlay: a vehicle's HUD %s", on ? "where the vehicle points (hudseat 1)" : "on the face, as before (hudseat 0)");
}

void SetHudScale(float k) {
    const float kept = eyefx::HudScale(k);
    if (g_hudScale.exchange(kept) != kept)
        Log("Overlay: the HUD drawn %.2f times its size about each eye's middle (hudscale); %s", kept, kHudWordsReach);
}

void SetHudEye(int mode) {
    const int kept = mode > 0 ? 1 : 0;
    if (g_hudEye.exchange(kept) == kept)
        return;
    {
        std::lock_guard lock(g_shadersMutex);
        g_readsScene.clear();  // (which sheets count as a scene's picture goes by it: ReadsSquare)
    }
    Log("Overlay: the HUD and the pause menu%s", kept ? ", and the main menu when it's reached from a mission, laid into each eye's square, whatever viewport they're "
                                                        "drawn with; the menus' mouse stays where it was (hudeye 1)"
                                                      : " where the viewport they're drawn with puts them, as before (hudeye 0)");
}

void LogNextFrame() {
    g_logFrame = 1;
}

void SetHudFix(int mode) {
    if (g_hudFix.exchange(mode) != mode)
        Log("Overlay: HUD experiment %d", mode);
}

void SetHudGrab(bool on, float x0, float y0, float x1, float y1, int width) {
    std::lock_guard lock(g_grabMutex);
    const bool changed = g_grabWant.on != on || (on && (g_grabWant.rect.x0 != x0 || g_grabWant.rect.y0 != y0 || g_grabWant.rect.x1 != x1 ||
                                                       g_grabWant.rect.y1 != y1 || g_grabWant.width != width));
    g_grabWant.on = on;
    g_grabWant.holeCount = 0;
    if (on)
        g_grabWant.rect = {x0, y0, x1, y1}, g_grabWant.width = width, g_grabWant.cornerWide = g_grabWant.cornerTall = 0.0f, g_grabWant.hide = false;
    if (!on)
        Drop(g_grab.srv), Drop(g_grab.rtv), Drop(g_grab.tex), g_grab.w = g_grab.h = 0, g_grabWant.hide = false;
    if (changed)
        Log("Overlay: the HUD grab %s", on ? "on" : "off");
}

void SetHudGrabHoles(const float (&a)[4], const float (&b)[4]) {
    std::lock_guard lock(g_grabMutex);
    if (!g_grabWant.on)
        return;
    g_grabWant.holes[0] = {a[0], a[1], a[2], a[3]};
    g_grabWant.holes[1] = {b[0], b[1], b[2], b[3]};
    if (g_grabWant.holeCount != 2)
        Log("Overlay: left out of the eyes' HUD: %.3f %.3f to %.3f %.3f and %.3f %.3f to %.3f %.3f of its viewport", a[0], a[1], a[2], a[3], b[0], b[1],
            b[2], b[3]);
    g_grabWant.holeCount = 2;
}

void SetHudExtraHole(const float* rect) {
    std::lock_guard lock(g_grabMutex);
    const bool want = rect != nullptr;
    if (want != g_grabWant.extra) {
        if (want)
            Log("Overlay: also left out of the eyes' HUD: %.3f %.3f to %.3f %.3f of its viewport", rect[0], rect[1], rect[2], rect[3]);
        else
            Log("Overlay: the extra rectangle back in the eyes' HUD");
    }
    g_grabWant.extra = want;
    if (want)
        g_grabWant.extraHole = {rect[0], rect[1], rect[2], rect[3]};
}

void SetHudGrabCorner(float wide, float tall, int width, bool hide) {
    std::lock_guard lock(g_grabMutex);
    const bool changed = !g_grabWant.on || g_grabWant.cornerWide != wide || g_grabWant.cornerTall != tall || g_grabWant.width != width ||
                         g_grabWant.hide != hide;
    g_grabWant.on = true;
    g_grabWant.cornerWide = wide, g_grabWant.cornerTall = tall, g_grabWant.width = width, g_grabWant.hide = hide;
    if (changed)
        Log("Overlay: the HUD grab on: the bottom-left corner %.3f x %.3f of the HUD's height into %d px wide%s", wide, tall, width,
            hide ? ", left out of the eyes' HUD" : "");
}

bool HudGrab(ID3D11ShaderResourceView** out, int* width, int* height, int* draws) {
    std::lock_guard lock(g_grabMutex);
    const uint32_t frame = g_frameNumber.load(std::memory_order_relaxed);
    // (Present asks after NewFrame has counted the next frame: the picture drawn in the frame just finished is one behind.)
    if (!g_grabWant.on || !g_grab.srv || frame - g_grab.frame > 2)
        return false;
    g_grab.srv->AddRef();
    *out = g_grab.srv;
    if (width)
        *width = g_grab.w;
    if (height)
        *height = g_grab.h;
    if (draws)
        *draws = g_grab.draws;
    return true;
}

void SetHudSkipTextures(const uint32_t (&sizes)[4]) {
    bool changed = false;
    for (int i = 0; i < 4; ++i)
        changed |= g_hudSkipTex[i].exchange(sizes[i]) != sizes[i];
    if (changed)
        Log("Overlay: HUD draws with textures %ux%u %ux%u left out (hudskiptex)", sizes[0] >> 16, sizes[0] & 0xFFFF,
            sizes[1] >> 16, sizes[1] & 0xFFFF);
}

void SetHudSkip(const uint64_t (&bits)[4]) {
    bool changed = false;
    for (int i = 0; i < kSkippable / 64; ++i)
        changed |= g_hudSkip[i].exchange(bits[i]) != bits[i];
    if (changed)
        Log("Overlay: HUD draws left out: %s", bits[0] | bits[1] | bits[2] | bits[3] ? "some (hudskip)" : "none");
}

#include "overlay_partblur.inl"

bool Draw(ID3D11DeviceContext* ctx, UINT count, const std::function<void()>& draw, bool indexed, UINT start,
          INT base) {
    if (t_reissuing)
        return false;  // a held effect drawn again for the right eye (Reissue): as it is
    if (podhalf::On())
        return podhalf::Draw(ctx, count, draw);  // (the jet's targeting pod's one view drawn smaller, weapon.txt "podscale 2": no eyes on the window then)
    // "hudeye": a piece of the HUD or of the pause menu, if it's onto the window (below): a text of any length too.
    const bool hudTime = HudTime() || (vrmenu::Taking() && g_eyePictures.load(std::memory_order_relaxed) == 2), hudPiece = hudTime && indexed;
    // Only with the eyes side by side, the right eye's view placed at the window's left edge like
    // the left eye's (views.cpp), and only small draws at that edge: an eye's frame there, or the
    // whole window's.
    if ((count > kMostVertices && !hudPiece) || !views::RightEyeAtLeft() || scopeview::Drawing())
        return false;
    D3D11_VIEWPORT viewport;
    UINT viewports = 1;
    ctx->RSGetViewports(&viewports, &viewport);
    const bool atEdge = viewports == 1 && viewport.TopLeftX == 0.0f && viewport.TopLeftY == 0.0f && viewport.Height >= 1000.0f;
    const bool window = atEdge && viewport.Width == 2.0f * viewport.Height, eye = atEdge && viewport.Width == viewport.Height;
    if (!window && !eye) {
        if (hudPiece && viewports == 1)
            NoteLeft(Left::kViewport, ctx, count, viewport);
        return false;
    }
    // (Into a picture of the HUD's own, or into a scene from another context: not on the window, so nothing to lay. As the game draws it.)
    if (hudPiece && !OntoWindow(ctx))
        return false;
    const UINT eyeSize = static_cast<UINT>(viewport.Height);
    const bool blended = Blended(ctx);
    // (A piece of the HUD's drawn unblended, unless it reads a scene's picture, is a piece like any other: none seen, its masks come blended. Taken for an
    // eye's picture as before, it would be counted as one, and all the HUD after it left alone.)
    if (!blended && !(hudPiece && !ReadsScene(ctx, eyeSize))) {
        // An eye's picture onto the window (unblended, over the whole window): the left eye's comes
        // out where it belongs; the right eye's comes out at the left edge too and goes into the
        // right half. (Placed at the right by the game, its screen effects worked from that place
        // against pictures only an eye wide: while suppressed, the whole right eye was smeared into
        // streaks, the user's right eye blinded: their video, 2026-10-30.)
        if (!window)
            return false;
        if (HudEye() > 0 && g_eyePictures.load(std::memory_order_relaxed) < 2 && ReadsSquare(ctx, eyeSize, 2)) {
            g_viewPictures.fetch_add(1, std::memory_order_relaxed);
            if (!ReadsSquare(ctx, eyeSize, 1))
                g_blurredPictures.fetch_add(1, std::memory_order_relaxed);
        }
        if (g_watchBlur.load(std::memory_order_relaxed) && g_eyePictures.load(std::memory_order_relaxed) < 2 && ReadsSquare(ctx, eyeSize, 2) &&
            !ReadsSquare(ctx, eyeSize, 1))
            g_blurSeen.fetch_add(1, std::memory_order_relaxed);
        const int picture = g_eyePictures.fetch_add(1, std::memory_order_relaxed);
        if (picture < 2)
            gputime::Stamp(picture == 0 ? gputime::kLeftEye : gputime::kRightEye, ctx);
        if (picture < 2)
            camera::NoteEyePicture(picture);  // (which of the frame's main-view uploads came before an eye's picture went out: what the picture is named by, camera.h)
        if (picture < 2 && gripicon::Watching()) {
            t_reissuing = true;
            gripicon::EyePicture(ctx, picture);  // (the grip icon: this eye's cameras and its depth, while they are its own)
            t_reissuing = false;
        }
        if (picture != 1)
            return false;
        const bool done = IntoRightHalf(ctx, draw);
        if (done)
            Reissue(ctx);  // "fxhold": what only the first view drew, into the right eye too, over its picture
        if (done) {
            t_reissuing = true;
            flasheyes::Step(ctx);  // "flasheyes": a white-out in one eye's picture alone put into the other too (its own draws left as they are)
            // "scenebag": dark round the bag over his head at Fear No Evil's end, under the HUD. The left eye's picture has its own passes over it already; the right eye's come yet if the first view
            // drew any, and drawn over the dark its depth of field put the blurred room back round the bag (the right eye alone, 2026-12-23): then its half is laid after them.
            bool toCome = false;
            {
                std::lock_guard lock(g_shadersMutex);
                toCome = !g_ownPasses.empty();
            }
            scenebagrun::Lay(ctx, toCome ? 1 : 3);
            g_bagWaits = toCome;
            t_reissuing = false;
        }
        return done;
    }
    const int pictures = g_eyePictures.load(std::memory_order_relaxed);
    if (pictures != 1 && pictures != 2)
        return false;
    // Between the pictures the second view's own scene is drawn too: only what goes onto the window is looked at further.
    if (pictures == 1 && !OnWindow(ctx))
        return false;
    // A film's frame on the headset's screen (its one picture the film): whatever goes over it is the game's, as it draws it.
    if (pictures == 1 && g_film.load(std::memory_order_relaxed))
        return false;
    if (pictures == 2 && !hudTime && HudEye() > 0)
        NoteLeft(Left::kNotBothViews, ctx, count, viewport);
    ID3D11PixelShader* const ps = PixelShader(ctx);
    const uint64_t sum = ps ? shaders::ChecksumOf(ps) : 0;
    // The suppression blur (#126, the owner: being suppressed "can be really bothersome"; its size the server's, 2026-12-27): none of it: left out of both eyes
    // (true: taken as drawn, the game's draw not made). A part: drawn as ever, then the picture from before laid back over it by the rest. Its darkening,
    // if the tone map's, stays.
    static thread_local bool s_partly = false;
    if (sum == eyefx::kClearMiddle && !s_partly) {
        const float share = g_blurShare.load(std::memory_order_relaxed);
        static std::atomic<bool> s_seen{false};
        if (!s_seen.exchange(true))
            Log("Overlay: the game draws its suppression blur (the first time; %.0f%% of it wanted)", share * 100.0f);
        if (share <= 0.0f)
            return true;
        if (share < 1.0f && partblur::Keep(ctx)) {
            s_partly = true;
            if (!Draw(ctx, count, draw, indexed, start, base))
                draw();
            s_partly = false;
            partblur::LayBack(ctx, 1.0f - share);
            static std::atomic<bool> s_told{false};
            if (!s_told.exchange(true))
                Log("Overlay: the suppression blur drawn in part for the first time (%.0f%% of it)", share * 100.0f);
            return true;
        }
    }
    const bool dofRoute = g_dofRoute.load(std::memory_order_relaxed);
    // A view's own depth of field composite (eyefx.h), by what it is: the first view's drawn into the left eye between the pictures, the second view's into
    // the right half only, whatever viewport it comes with ("dofroute 0": by the viewport alone, as before). Onto the window only.
    const bool dof = eyefx::IsDofComposite(sum) && (pictures == 1 || OnWindow(ctx));
    if (pictures == 1) {
        if (dof)
            NoteDof(sum, 1, window, dofRoute);
        if (dof && dofRoute) {
            std::lock_guard lock(g_shadersMutex);
            g_ownPasses.push_back({ps, count, sum});
            return false;  // as the game draws it: the left eye's own
        }
        // Between the eyes' pictures: the first view's own effects onto the window (its damage
        // effect pass). The game keeps the player's damage for the second view, the right eye's
        // (the screen's blood came in its pass, not the first's): the first's is left out, the
        // second's goes into both eyes. Its shaders are noted to draw the second's alike.
        if (eye) {
            // "fxreaders": one that reads its view's picture is that view's own, as the depth of field is.
            const bool reads = (g_readers.load(std::memory_order_relaxed) || g_hold.load(std::memory_order_relaxed)) && ReadsScene(ctx, eyeSize);
            if (reads && g_readers.load(std::memory_order_relaxed)) {
                std::lock_guard lock(g_shadersMutex);
                g_ownPasses.push_back({ps, count, sum});
                CensusAdd(sum, kOwnPass, count);
                return false;  // as the game draws it: the left eye's own
            }
            std::lock_guard lock(g_shadersMutex);
            // "fxhold": one the second view hasn't matched three frames running, drawn into the left eye as it is and held for the right (not one that reads
            // its view's picture: the right half would get the left eye's).
            if (g_hold.load(std::memory_order_relaxed) && ps && sum && !reads && StreakOf(sum) >= kHoldAfter &&
                Hold(ctx, indexed, count, start, base, sum)) {
                const HudPlace cover = CoverPlaceFor(viewport.Height);
                if (!cover.Any())
                    return false;
                SayCover(sum, count, cover, viewport.Height);
                const lensround::Bigger finer(cover.k);
                const eyefx::EyeSplit split = eyefx::SplitForEyes(viewport.Height, cover.k, static_cast<float>(cover.shift));
                return DrawPlaced(ctx, draw, viewport, viewport.Height, cover.Whole(), split.leftDx, static_cast<float>(cover.down), 0, split.leftEnd);  // (false: as the game draws it)
            }
            if (ps)
                g_eyeEffects.push_back({ps, count, sum});
            return true;
        }
        return false;
    }
    // After the right eye's picture, all onto the window, the player's damage effects and the HUD,
    // into both eyes: as the game draws it (at the left, with the right eye's view placed there),
    // and for the right eye, a copy a half to the right, or for what reads the scene by where on the
    // window it is (the damage effect pass, a part of the HUD reading an eye's scene), into the
    // right half as it comes out at the left.
    // A depth of field composite of the second view's is the right eye's own (into the right half only) when the first view drew its twin into the left eye
    // this frame (g_ownPasses, by checksum, one for one); drawn by the second view alone it goes as before 2026-11-25, by its viewport (an eye's into both
    // eyes, the window's into the right half), so no eye goes without what the views drew (the review of 2e323f2: the right eye's only, the left eye's none).
    bool ownPass = false, eyeEffect = false, heldTwin = false;
    if (dof && dofRoute) {
        std::lock_guard lock(g_shadersMutex);
        for (auto it = g_ownPasses.begin(); it != g_ownPasses.end(); ++it)
            if (it->sum == sum) {
                ownPass = true;
                g_ownPasses.erase(it);
                break;
            }
        if (!ownPass)
            CensusAdd(sum, kDofSecondAlone, count);
    }
    if (dof)
        NoteDof(sum, 2, window, dofRoute, ownPass || !dofRoute);
    if (eye && ps) {
        std::lock_guard lock(g_shadersMutex);
        if (!ownPass && g_readers.load(std::memory_order_relaxed))
            for (auto it = g_ownPasses.begin(); it != g_ownPasses.end(); ++it)
                if (it->ps == ps && it->count == count) {
                    ownPass = true;
                    g_ownPasses.erase(it);
                    break;
                }
        if (!ownPass)
            for (int i = 0; i < g_heldCount && !heldTwin; ++i)
                if (g_held[i].psKey == ps && g_held[i].count == count) {
                    heldTwin = true;  // the second view drew it after all: the held one serves both eyes this frame, and none is held from the next
                    g_matchedSums.push_back(g_held[i].sum);
                }
        if (!ownPass && !heldTwin)
            for (auto it = g_eyeEffects.begin(); it != g_eyeEffects.end(); ++it)
                if (it->ps == ps && it->count == count) {
                    eyeEffect = true;
                    g_matchedSums.push_back(it->sum);
                    g_eyeEffects.erase(it);
                    break;
                }
    }
    const int index = g_hudIndex.fetch_add(1, std::memory_order_relaxed);
    if (heldTwin)
        return true;
    if (index < kSkippable && (g_hudSkip[index / 64].load(std::memory_order_relaxed) >> (index % 64) & 1)) {
        if (g_logFrame.load(std::memory_order_relaxed) == 2)
            Log("Overlay: HUD draw %d (%u) left out (hudskip)", index, count);
        return true;
    }
    if (g_hudSkipTex[0].load(std::memory_order_relaxed)) {
        const uint32_t size = FirstTextureSize(ctx);
        for (const auto& skip : g_hudSkipTex)
            if (size && skip.load(std::memory_order_relaxed) == size)
                return true;
    }
    // The game's own crosshair: four ticks round the middle of the view, each a 6-index quad on its
    // 128x64 compressed sheet (found 2026-10-31 in the headset's own pictures while the user was shot
    // at: faint against the sky, so hard to see in the mirror; the user's "crosshair when I take
    // damage"). In 30 frames nothing else of the HUD drew with a texture that size and kind.
    // BF3's own hit indicator (hudmarks.h): the X round the middle of the view at a hit, four 6-index quads (eight at its strongest) on its own 16x16 BC3
    // sheet; the seat's the same movie. Left out ("hitmarkers 1": kept): its sheet by the mark its making left on it, a 16x16 BC3 quad with no mark by
    // its size. (Only a draw of a few quads asks: every count the movie can make, nothing of the text's long runs. One look at the first texture serves
    // both rules.)
    // (An unblended draw is neither: the sheet in its first slot is the draw's before it.)
    const bool crossRule = blended && count == 6 && !g_keepCrosshair.load(std::memory_order_relaxed);
    const bool hitRule = blended && !g_keepHitMarkers.load(std::memory_order_relaxed) && count % 6 == 0 && count <= 48;
    D3D11_TEXTURE2D_DESC firstTexture{};
    hudmarks::Mark mark = hudmarks::kNone;
    const bool haveTexture = blended && count % 6 == 0 && count <= 48 && FirstTextureDesc(ctx, firstTexture, mark);
    // The red arcs where a hit came from: their own sheet by its mark, whatever the crosshair's word says ("huddamage", "gamehud").
    if (haveTexture && mark == hudmarks::kDamageArcs)
        cardplay::NoteHit();  // (he is shot at: no picture of the controls now)
    if (haveTexture && mark == hudmarks::kDamageArcs && !g_keepDamageArcs.load(std::memory_order_relaxed))
        return true;
    if (crossRule && haveTexture && mark != hudmarks::kDamageArcs && firstTexture.Width == 128 && firstTexture.Height == 64 && firstTexture.Format == DXGI_FORMAT_BC3_UNORM)
        return true;
    if (hitRule && haveTexture &&
        hudmarks::LeaveOut(false, count, firstTexture.Width, firstTexture.Height, static_cast<int>(firstTexture.Format), firstTexture.MipLevels, mark)) {
        NoteHitMarkOut(index, count, mark);
        return true;
    }
    const bool reads = ReadsScene(ctx, eyeSize);
    // The second view's own pass over its whole picture: the depth of field, the suppression blur (a
    // window-wide quad reading its eye's blurred scene, PS checksum 2b2ca40a51aa1b4d). The first view drew its
    // own over the left eye between the pictures (the blur study: with all of this phase left out the left eye
    // is blurred, fine detail 0.02-0.12 against the sharp right eye's 1.7-33). Drawn at the left too, under fire
    // the left eye showed the right eye's blurred picture (correlation 0.98-1.00 at no shift: no depth): only
    // into the right half. (By what it is too: ownPass.)
    const bool viewPass = (window && reads && !eyeEffect) || ownPass;
    // The census: something reading an eye's picture with an eye's viewport after the right eye's picture, that is neither a matched effect nor a view's own
    // pass (a part of the HUD, or the second view's effect the first view had none of): drawn at the left and into the right half, as before. (A depth of
    // field composite drawn by the second view alone has its own row.)
    if (eye && reads && !eyeEffect && !ownPass && !dof) {
        std::lock_guard lock(g_shadersMutex);
        CensusAdd(sum, kEyeReader, count);
    }
    // A piece of the game's menu while one is up: into the menu's own picture, which stands still in the room (vrmenu.h), and into neither eye.
    if (hudPiece && !reads && !eyeEffect && !viewPass && !dof && vrmenu::Take(ctx, draw))
        return true;
    // The picture before the HUD, once a frame (the orange markers), after the blur and the damage passes:
    // taken before them, the blur's spreading of orange sparks and warm light counted as the HUD's orange
    // and the sharp picture went back round it, square patches in the blur (the user, 17:20).
    // Not under the pause menu (with "hudeye"; its blur, the soldier there): its header ("CURRENT MISSION") and its boxes' titles are orange themselves and
    // went with the markers, everything within 40 px put back to the blur: patches over them, their edges on the mask's 32 px grid (build\survey\loading_1216).
    if (!eyeEffect && !viewPass) {
        LayBagRest(ctx, true);
        gputime::Stamp(gputime::kHudStart, ctx);
        // (Nor in any other menu of the game's: menustate.h. The main menu reached from a mission has no soldier, and its orange titles went the same way.)
        if (!menustate::Up() && (g_blurredPictures.load(std::memory_order_relaxed) < 2 || !g_soldier.load(std::memory_order_relaxed)))
            TakeBefore(ctx);
    }
    // The HUD's place ("huddepth", "hudscale"): its own draws only, never the eye effects (a screen-locked tint reads as a visor), a view's own passes, nor
    // a depth of field composite drawn by the second view alone (as before, unmoved).
    const bool hud = !eyeEffect && !viewPass && !dof;
    // "hudplace": a piece of the HUD where hudplace.h has it, in each eye, or not at all (off: one atomic read). What it leaves alone goes on as before.
    if (hudplace::Pair put; hudplace::On() && hudPiece && hud && !reads &&
                            hudplace::Place(ctx, sum, count, viewport.Height, g_blurredPictures.load(std::memory_order_relaxed),
                                            g_soldier.load(std::memory_order_relaxed), &FirstTextureSize, put) &&
                            (put.what == hudplace::What::kOut || DrawPanel(ctx, draw, viewport, put.eye))) {
        if (put.what == hudplace::What::kOut) {
            if (g_logFrame.load(std::memory_order_relaxed) == 2) {
                Log("Overlay: HUD draw %d: %u, left out (the %s panel: weapon.txt gamehud 1 shows it)", index, count, hudplace::kPanelName[put.panel]);
                LogHudConstants(ctx, index);
            }
            return true;
        }
        ++g_hudDraws;
        ++g_hudCopies;
        if (g_logFrame.load(std::memory_order_relaxed) == 2) {
            Log("Overlay: HUD draw %d: %u, %s viewport, HUD, placed in each eye (hudplace): %.0f %.0f %.0fx%.0f and %.0f %.0f; PS %p (%016llx)", index, count,
                window ? "window" : "eye", put.eye[0].x, put.eye[0].y, put.eye[0].w, put.eye[0].h, put.eye[1].x, put.eye[1].y, static_cast<void*>(ps),
                static_cast<unsigned long long>(sum));
            LogHudConstants(ctx, index);
            if (indexed && count <= 12)
                LogHudVertices(ctx, index, count, start, base);
        }
        return true;
    }
    // What lies over an eye's whole picture, an effect of the views' own or the blood that comes with the HUD: about straight ahead, over every corner (CoverPlaceFor).
    const bool cover = !reads && !viewPass && !dof && (eyeEffect || sum == eyefx::kBlood);
    const HudPlace place = cover ? CoverPlaceFor(viewport.Height) : hud ? HudPlaceFor(viewport.Height, window || OnWindow(ctx)) : HudPlace{};
    if (place.gone) {
        ++g_hudDraws;
        return true;
    }
    if (cover && place.Any())
        SayCover(sum, count, place, viewport.Height);
    const lensround::Bigger finer(cover ? place.k : 1.0f);  // (the drops' pattern counted finer where they're laid bigger: lensround.h)
    const float eyePixels = viewport.Height;
    // The minimap on the left wrist (#53): its corner left out of the eyes' copies of the HUD's own draws into the window (as grabbed: GrabHud).
    // (Up to three holes: the draw cut round the last inside each band round the one before; an inner DrawOutside takes its band's scissor as its clip.)
    hudgrab::Rect holes[3];
    // (The game's own pictures it draws the HUD from, a 1024x1024 one, are square too: only what goes onto the window.)
    const bool ontoWindow = hud && !reads && (window || OnWindow(ctx));
    const int holeCount = ontoWindow ? HolesWanted(viewport, holes) : 0;
    const bool hideHole = holeCount > 0;
    const std::function<void()> third = [&] { DrawOutside(ctx, draw, holes[2]); };
    const std::function<void()> inner = [&] { DrawOutside(ctx, holeCount > 2 ? third : draw, holes[1]); };
    const std::function<void()> outside = [&] { DrawOutside(ctx, holeCount > 1 ? inner : draw, holes[0]); };
    const std::function<void()>& eyeDraw = hideHole ? outside : draw;
    // "hudeye": one that comes with the window's viewport goes out with an eye's, as it does while a damage effect's pass has left that one set; its scissor
    // rectangles (none seen) go with it. A mask is a draw like any other: laid alike, it cuts what it cut. (What reads a scene's picture isn't the HUD's: above.)
    const bool lay = hudPiece && window && hud;
    if (hudTime && !indexed && window && hud)
        NoteLeft(Left::kNoIndices, ctx, count, viewport);
    const LaidInEye laid(ctx, viewport, lay);
    const D3D11_VIEWPORT& at = laid.At();
    // Each eye's part of a placed draw, by the half of the window it came from (eyefx.h SplitForEyes; one laid in the eye's square has nothing past it).
    const eyefx::EyeSplit split = place.Split(eyePixels);
    const float down = static_cast<float>(place.down);
    // "hudfix": 1 the left eye's copy without the depth-stencil view, 2 no left copy, 3 no right copy.
    const int fix = g_hudFix.load(std::memory_order_relaxed);
    bool leftPlaced = false;
    if (fix == 1)
        DrawWithoutDepth(ctx, draw);
    else if (fix != 2 && !viewPass) {
        // The left eye's: its half moved right by its share, kept out of the right eye's half.
        leftPlaced = place.Any() && DrawPlaced(ctx, eyeDraw, at, eyePixels, place.Whole(), split.leftDx, down, 0, split.leftEnd);
        if (!leftPlaced)
            eyeDraw();
    }
    // What a draw over the whole window puts in its right half (the right eye's alone: the ammo's piece) is drawn there with the right eye's place, before
    // the copy as the left eye's draw drew it before; else the left eye's cut leaves it out (a Pimax's off-centre pictures lost the ammo, 2026-12-17).
    if (leftPlaced && fix != 3 && at.TopLeftX + at.Width > eyePixels + 0.5f) {
        DrawPlaced(ctx, eyeDraw, at, eyePixels, place.Whole(), split.rightDx, down, split.rightFrom, static_cast<LONG>(2.0f * eyePixels));
        static std::atomic<bool> s_said{false};
        if (!s_said.exchange(true))
            Log("Overlay: the HUD over the whole window placed for each eye: its right half drawn into the right eye alone (moved %+.0f px), each eye's part "
                "cut where its half ends (the left eye's at %ld, the copy at %ld)", split.rightDx, static_cast<long>(split.leftEnd),
                static_cast<long>(split.copyEnd));
    }
    const bool intoHalf = fix != 3 && (eyeEffect || reads || ownPass) && IntoRightHalf(ctx, eyeDraw, hud || cover ? &place : nullptr, &at);
    if (viewPass)
        LayBagRest(ctx, false);
    if (!intoHalf && fix != 3) {
        // The right eye's: the left half a whole eye to the right less its share, kept out of the left eye's half and cut where that half ends.
        if (!place.Any() || !DrawPlaced(ctx, eyeDraw, at, eyePixels, place.Whole(), split.copyDx, down, static_cast<LONG>(eyePixels), split.copyEnd))
            DrawMovedRight(ctx, eyeDraw, at);
    }
    // The HUD grab (#53): the HUD's own draws (not what reads the scene) once more, unplaced, into the mod's picture of a part of its layout.
    if (ontoWindow)
        GrabHud(ctx, draw, viewport);
    if (fix != 2)
        ++g_hudDraws;
    if (fix != 3)
        ++g_hudCopies;
    if (lay)
        ++g_hudLaid;
    if (g_logFrame.load(std::memory_order_relaxed) == 2) {
        Log("Overlay: HUD draw %d: %u, %s viewport, %s%s, right eye's copy %s; PS %p (%016llx)%s%s%s", index, count,
            window ? "window" : "eye", ownPass ? "a view's own pass" : eyeEffect ? "the eye effect" : "HUD", reads ? " reading the scene" : "",
            intoHalf ? "drawn into its half" : "moved right", static_cast<void*>(ps), static_cast<unsigned long long>(sum),
            place.Any() ? " (placed: each eye's share of the HUD's depth and its scale)" : "", lay ? " (laid into the eye's square: hudeye)" : "",
            blended ? "" : " (unblended)");
        LogHudConstants(ctx, index);
        if (indexed && count <= 12)
            LogHudVertices(ctx, index, count, start, base);
    }
    if (g_logged.fetch_add(1, std::memory_order_relaxed) == 0)
        Log("Overlay: the right eye's view is drawn as the left eye's and moved into its half; the HUD in both eyes");
    return true;
}

}
