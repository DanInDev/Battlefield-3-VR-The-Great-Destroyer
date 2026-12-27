#include "gripicondraw.h"

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "gripiconart.h"

namespace {

namespace art = gripiconart;

// Everything in the drawing's units; `at` is where in it the pixel is. Four samples a pixel (a turned grid), so a thin line stays even at any size.
const char kHlsl[] = R"(
cbuffer Icon : register(b0)
{
    float4 g_corners[4];
    float4 g_box;      // left, top, right, bottom
    float4 g_look;     // alpha, lit, bright, the hold's share (below 0: none)
    float4 g_beat;     // the tap's beat, the end's flash (below 0: none), the trigger's (1), two arrows (1)
    float4 g_arrow;    // the arrow moved; the second one from it
    float4 g_label;    // which, how far down, half its width and height
    float4 g_words;    // alpha, how far down, half their width and height
    float4 g_mask;     // on, 1 / the eye's side in pixels, the eye's left, a target in linear light
    float4 g_depthed;  // the mask's own: near, k, nearer than this is the player's, the icon's distance; the icon's: how strong the dark under its words is
};
Texture2DArray<float4> g_layers : register(t0);
Texture2DArray<float4> g_labels : register(t1);
Texture2D<float4> g_sentence : register(t2);
Texture2D<float> g_hands : register(t3);
Texture2D<uint2> g_marks : register(t4);  // (the depth's stencil; none: 0)
SamplerState g_smooth : register(s0);

struct Between
{
    float4 position : SV_Position;
    float2 at : TEXCOORD0;
};

Between VS(uint id : SV_VertexID)
{
    Between o;
    o.position = g_corners[id];
    o.at = float2((id & 1) ? g_box.z : g_box.x, (id & 2) ? g_box.w : g_box.y);
    return o;
}

float Erf(float x)
{
    float s = x * x;
    return sign(x) * sqrt(saturate(1.0 - exp(-s * (1.2732395 + 0.147 * s) / (1.0 + 0.147 * s))));
}
// A line 2h wide, blurred by s, at d from its middle.
float Band(float d, float h, float s)
{
    float k = 0.70710678 / s;
    return 0.5 * (Erf((d + h) * k) - Erf((d - h) * k));
}
float3 Linear(float3 c) { return c <= 0.04045 ? c / 12.92 : pow(abs(c + 0.055) / 1.055, 2.4); }
float3 Gamma(float3 c) { return c <= 0.0031308 ? c * 12.92 : 1.055 * pow(abs(c), 1.0 / 2.4) - 0.055; }
float4 Over(float4 under, float4 top) { return top + under * (1.0 - top.a); }
float4 Part(float2 p, float layer, float2 dx, float2 dy)
{
    return g_layers.SampleGrad(g_smooth, float3(p / REACH2 + 0.5, layer), dx / REACH2, dy / REACH2);
}
// The dark close round a letter, by how much of the light round it (its own glow) is there: under everything, so that white letters stand on a bright wall as
// on a dark one. A dark ground it leaves as it is: the colour is one's own.
float Shade(float light) { return g_depthed.w * smoothstep(0.02, 0.45, light); }
// The drawing's ring of light (its filter "ringglow") at d from the middle of a line 2h wide.
float RingGlow(float d, float h)
{
    float b = Band(d, h, 20.0), a = Band(d, h, 5.0);
    return 1.0 - (1.0 - b) * (1.0 - b) * (1.0 - a);
}

float4 Icon(float2 p, float2 dx, float2 dy, float px)
{
    float r = length(p);
    float4 label = 0.0, words = 0.0;
    float2 l = float2(p.x, p.y - g_label.y) / (2.0 * g_label.zw);
    if (all(abs(l) < 0.5))
        label = g_labels.SampleGrad(g_smooth, float3(l + 0.5, g_label.x), dx / (2.0 * g_label.zw), dy / (2.0 * g_label.zw));
    float2 w = float2(p.x, p.y - g_words.y) / (2.0 * g_words.zw);
    if (g_words.x > 0.0 && all(abs(w) < 0.5))
        words = g_sentence.SampleGrad(g_smooth, w + 0.5, dx / (2.0 * g_words.zw), dy / (2.0 * g_words.zw)) * g_words.x;
    float lit = g_look.y, arrow = lerp(0.35, 1.0, lit);
    float4 first = Part(p - g_arrow.xy, 4, dx, dy) * arrow, second = 0.0;
    if (g_beat.w > 0.5)
        second = Part(p - g_arrow.xy - g_arrow.zw, 4, dx, dy) * (0.95 * arrow);
    float dark = 1.0 - (1.0 - Shade(label.a)) * (1.0 - Shade(words.a)) * (1.0 - Shade(first.a)) * (1.0 - Shade(second.a));
    float4 c = float4(0.020, 0.040, 0.063, 1.0) * dark;  // (#050a10)
    if (g_beat.x >= 0.0) {  // the tap's rings going out, 28 units a beat: at its start as drawn (166 and 194)
        for (int n = 0; n < 3; ++n) {
            float R = RING + 28.0 * (n + g_beat.x);
            float a = RingGlow(r - R, 0.5 * max(1.0, 7.0 - (R - 166.0) / 14.0)) * max(0.0, 0.62 - (R - 166.0) * 0.30 / 28.0) * saturate((R - RING) / 16.0);
            c = Over(c, float4(0.239, 0.612, 0.941, 1.0) * a);
        }
    }
    c = Over(c, Part(p, 0, dx, dy));
    if (g_look.w >= 0.0) {  // the hold: a round-ended line from the top, clockwise, with the drawing's hot glow
        float whole = 6.2831853 * saturate(g_look.w);
        float angle = atan2(p.x, -p.y);
        angle += angle < 0.0 ? 6.2831853 : 0.0;
        float along = min(angle, whole - angle) * RING;  // (inside: how far from the nearer end; outside: below 0)
        along = angle > whole ? -min(angle - whole, 6.2831853 - angle) * RING : along;
        along = g_look.w >= 0.999 ? 1000.0 : along;
        float2 tip = RING * float2(sin(whole), -cos(whole));
        float d = along >= 0.0 ? abs(r - RING) : min(length(p - float2(0.0, -RING)), length(p - tip));
        float body = saturate(0.5 + (6.5 - d) / px);
        float wide = Band(r - RING, 6.5, 14.0) * 0.5 * (1.0 + Erf((along + 3.0) * 0.70710678 / 14.0));
        float close = Band(r - RING, 6.5, 5.0) * 0.5 * (1.0 + Erf((along + 5.0) * 0.70710678 / 5.0));
        float4 a = float4(Linear(float3(0.165, 0.643, 1.0)), 1.0) * wide;
        a = Over(a, a);
        a = Over(a, float4(Linear(float3(0.561, 0.831, 1.0)), 1.0) * close);
        a = Over(a, float4(Linear(float3(0.902, 0.961, 1.0)), 1.0) * body);
        a.rgb = a.a > 0.0001 ? Gamma(saturate(a.rgb / max(a.a, 0.0001))) * a.a : 0.0;
        c = Over(c, a);
    }
    c = Over(c, Part(p, 1, dx, dy));
    c = Over(c, Part(p, 3, dx, dy) * (g_beat.z > 0.5 ? 1.0 : 1.0 - lit));
    c = Over(c, Part(p, g_beat.z > 0.5 ? 5.0 : 2.0, dx, dy) * lit);
    c = Over(Over(c, first), second);
    if (g_beat.y >= 0.0) {  // done: a white ring going out
        float R = RING + 62.0 * g_beat.y;
        c = Over(c, float4(0.60, 0.84, 1.0, 1.0) * (RingGlow(r - R, 4.5) * 0.9 * (1.0 - g_beat.y)));
    }
    float light = c.b / max(c.a, 0.0001);  // a jump brighter: what is lit goes towards white, the dark inside the ring stays
    c.rgb = lerp(c.rgb, c.a * float3(0.88, 0.96, 1.0), 0.6 * g_look.z * light * light);
    return Over(Over(c, label), words);
}

float4 PS(Between i) : SV_Target
{
    float2 dx = ddx(i.at), dy = ddy(i.at);
    float px = max(0.5 * (length(dx) + length(dy)), 0.0001);
    float2 hx = 0.6 * dx, hy = 0.6 * dy;
    float4 c = Icon(i.at + 0.125 * dx + 0.375 * dy, hx, hy, px) + Icon(i.at - 0.125 * dx - 0.375 * dy, hx, hy, px) +
               Icon(i.at + 0.375 * dx - 0.125 * dy, hx, hy, px) + Icon(i.at - 0.375 * dx + 0.125 * dy, hx, hy, px);
    c *= 0.25 * g_look.x;
    if (g_mask.x > 0.5)
        c *= g_hands.SampleLevel(g_smooth, float2(i.position.x - g_mask.z, i.position.y) * g_mask.y, 0);
    if (g_mask.w > 0.5)
        c.rgb = c.a > 0.0001 ? Linear(saturate(c.rgb / max(c.a, 0.0001))) * c.a : 0.0;
    return c;
}

// The mask, half the eye's side: 1 where the icon may show, 0 where the player's own hands and gun are nearer.
float PSMask(Between i) : SV_Target
{
    int2 at = int2(i.position.xy) * 2;
    float seen = 0.0;
    for (int n = 0; n < 4; ++n) {
        int3 p = int3(at + int2(n & 1, n >> 1), 0);
        float away = g_depthed.x / max(g_depthed.y - g_hands.Load(p), 0.0000001);
        seen += away < g_depthed.z || (away < g_depthed.w && (g_marks.Load(p).g & HANDS_MARK) != 0) ? 0.0 : 0.25;
    }
    return seen;
}
)";

struct Constants {
    float corners[4][4];
    float box[4], look[4], beat[4], arrow[4], label[4], words[4], mask[4], depthed[4];
};
static_assert(sizeof(Constants) == 192);

template <typename T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

// ---- What the thread makes ----
using Copies = std::vector<std::vector<uint8_t>>;
enum : int { kFree, kAsked, kPixels, kOnCard, kNone };
struct Words {
    std::wstring text;
    int state = kFree;
    int w = 0, h = 0;
    Copies pixels;
    ID3D11ShaderResourceView* view = nullptr;
    ULONGLONG used = 0;
};
constexpr int kWords = 24;
std::mutex g_mutex;                         // the words, and the thread's start
std::condition_variable* g_wake = nullptr;  // (made once with the thread, never freed: the game ends with it waiting)
std::atomic<bool> g_made{false};
ID3DBlob *g_vsCode = nullptr, *g_psCode = nullptr, *g_maskCode = nullptr;
std::string g_error;
Copies g_layerPixels[art::kLayers], g_labelPixels[gripicon::kLabels];
Words g_words[kWords];

// The words' cover by Windows' own text drawing, in one line, a capital about 32 of the drawing's units high: the game's prompts come in every language it
// ships, so these alone can't be shapes of the mod's.
bool CoverOf(const std::wstring& text, int& w, int& h, art::Plane& cover) {
    constexpr int kTall = 52, kSide = 34, kMostWide = 1408;
    bool east = false;
    for (wchar_t c : text)
        east |= c >= 0x2E80;
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc)
        return false;
    const wchar_t* const names[] = {east ? L"Yu Gothic UI" : L"Bahnschrift SemiBold", L"Segoe UI Semibold", L"Arial"};
    HFONT font = nullptr;
    HGDIOBJ before = nullptr;
    for (int i = 0; i < 3; ++i) {
        LOGFONTW f{};
        f.lfHeight = -kTall, f.lfWeight = FW_SEMIBOLD, f.lfQuality = ANTIALIASED_QUALITY, f.lfCharSet = DEFAULT_CHARSET;
        wcscpy_s(f.lfFaceName, names[i]);
        font = CreateFontIndirectW(&f);
        before = font ? SelectObject(dc, font) : nullptr;
        wchar_t is[LF_FACESIZE] = L"";
        GetTextFaceW(dc, LF_FACESIZE, is);
        if (i == 2 || _wcsicmp(is, names[i]) == 0)
            break;
        if (before)
            SelectObject(dc, before);
        if (font)
            DeleteObject(font);
    }
    SIZE size{};
    GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &size);
    w = ((std::min)(kMostWide, static_cast<int>(size.cx) + 2 * kSide) + 63) & ~63, h = (static_cast<int>(size.cy) + 2 * kSide + 15) & ~15;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = w, info.bmiHeader.biHeight = -h, info.bmiHeader.biPlanes = 1, info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bitmap = size.cx > 0 ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (bitmap && bits) {
        HGDIOBJ was = SelectObject(dc, bitmap);
        std::memset(bits, 0, static_cast<size_t>(w) * h * 4);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        RECT r{0, 0, w, h};
        DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        GdiFlush();
        cover.resize(static_cast<size_t>(w) * h);
        for (size_t i = 0; i < cover.size(); ++i)
            cover[i] = static_cast<const uint8_t*>(bits)[i * 4 + 1] / 255.0f;
        SelectObject(dc, was);
    }
    if (bitmap)
        DeleteObject(bitmap);
    if (before)
        SelectObject(dc, before);
    DeleteDC(dc);
    if (font)
        DeleteObject(font);
    return !cover.empty();
}

bool Compile() {
    char ring[16], reach[16], mark[16];
    std::snprintf(mark, sizeof(mark), "%u", gripicon::kHandsMark);
    std::snprintf(ring, sizeof(ring), "%.1f", art::kRing);
    std::snprintf(reach, sizeof(reach), "%.1f", 2.0f * art::kReach);
    const D3D_SHADER_MACRO macros[] = {{"RING", ring}, {"REACH2", reach}, {"HANDS_MARK", mark}, {nullptr, nullptr}};
    const struct {
        const char* entry;
        const char* target;
        ID3DBlob** code;
    } shaders[] = {{"VS", "vs_4_0", &g_vsCode}, {"PS", "ps_4_0", &g_psCode}, {"PSMask", "ps_4_0", &g_maskCode}};
    for (const auto& s : shaders) {
        ID3DBlob* errors = nullptr;
        const HRESULT hr = D3DCompile(kHlsl, sizeof(kHlsl) - 1, "gripicon", macros, nullptr, s.entry, s.target, 0, 0, s.code, &errors);
        if (errors && FAILED(hr))
            g_error.assign(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
        Let(errors);
        if (FAILED(hr)) {
            if (g_error.empty())
                g_error = "a shader didn't compile";
            return false;
        }
    }
    return true;
}

void Work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    if (Compile()) {
        for (int i = 0; i < art::kLayers; ++i)
            g_layerPixels[i] = art::Smaller(art::LayerOf(i).Bytes(), art::kLayer, art::kLayer);
        for (int i = 0; i < gripicon::kLabels; ++i)
            g_labelPixels[i] = art::Smaller(art::LabelPicture(gripicon::LabelText(i)).Bytes(), art::kLabelW, art::kLabelH);
    }
    g_made.store(true, std::memory_order_release);
    std::unique_lock lock(g_mutex);
    for (;;) {
        int next = -1;
        for (int i = 0; i < kWords && next < 0; ++i)
            if (g_words[i].state == kAsked)
                next = i;
        if (next < 0) {
            g_wake->wait(lock);
            continue;
        }
        const std::wstring text = g_words[next].text;
        lock.unlock();
        int w = 0, h = 0;
        art::Plane cover;
        Copies made;
        if (CoverOf(text, w, h, cover))
            made = art::Smaller(art::SentencePicture(w, h, cover).Bytes(), w, h, 5);
        lock.lock();
        Words& to = g_words[next];
        if (to.state == kAsked && to.text == text)
            to.w = w, to.h = h, to.pixels = std::move(made), to.state = to.pixels.empty() ? kNone : kPixels;
    }
}

// ---- What's on the card (the render thread's) ----
ID3D11Device* g_device = nullptr;  // (only compared, and used while the game draws with it: not held)
bool g_ready = false, g_failed = false;
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader *g_ps = nullptr, *g_maskPs = nullptr;
ID3D11ShaderResourceView *g_layers = nullptr, *g_labels = nullptr;
ID3D11SamplerState* g_sampler = nullptr;
ID3D11BlendState *g_blend = nullptr, *g_noBlend = nullptr;
ID3D11DepthStencilState* g_depthOff = nullptr;
ID3D11RasterizerState* g_raster = nullptr;
ID3D11Buffer* g_buffer = nullptr;
// Each eye's mask, half its side, and the depth it was made from.
struct Masked {
    ID3D11ShaderResourceView* view = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    UINT side = 0;
    bool made = false;  // since the last Draw
};
Masked g_masks[2];
ID3D11Texture2D* g_depth = nullptr;  // (held by its view)
ID3D11ShaderResourceView* g_depthView = nullptr;
ID3D11ShaderResourceView* g_marksView = nullptr;  // its stencil's; null where it has none

ID3D11ShaderResourceView* Texture(ID3D11Device* device, int w, int h, const Copies* const* slices, int count) {
    D3D11_TEXTURE2D_DESC d{};
    d.Width = w, d.Height = h, d.MipLevels = static_cast<UINT>(slices[0]->size()), d.ArraySize = count;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1, d.Usage = D3D11_USAGE_IMMUTABLE, d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    std::vector<D3D11_SUBRESOURCE_DATA> data;
    for (int s = 0; s < count; ++s)
        for (UINT m = 0; m < d.MipLevels; ++m)
            data.push_back({(*slices[s])[m].data(), static_cast<UINT>((w >> m) * 4), 0});
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    if (SUCCEEDED(device->CreateTexture2D(&d, data.data(), &texture)) && texture) {
        D3D11_SHADER_RESOURCE_VIEW_DESC v{};
        v.Format = d.Format;
        if (count > 1) {
            v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
            v.Texture2DArray.MipLevels = d.MipLevels, v.Texture2DArray.ArraySize = count;
        } else {
            v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            v.Texture2D.MipLevels = d.MipLevels;
        }
        device->CreateShaderResourceView(texture, &v, &view);
    }
    Let(texture);
    return view;
}

void Drop() {
    Let(g_vs), Let(g_ps), Let(g_maskPs), Let(g_layers), Let(g_labels), Let(g_sampler), Let(g_blend), Let(g_noBlend), Let(g_depthOff), Let(g_raster), Let(g_buffer);
    Let(g_depthView), Let(g_marksView);
    g_depth = nullptr;
    for (Masked& m : g_masks) {
        Let(m.view), Let(m.target);
        m = Masked{};
    }
    std::lock_guard lock(g_mutex);
    for (Words& w : g_words) {
        Let(w.view);
        if (w.state == kOnCard)
            w.state = kAsked;  // (made again for the next device)
    }
    if (g_wake)
        g_wake->notify_all();
    g_ready = g_failed = false;
    g_device = nullptr;
}

bool Make(ID3D11Device* device) {
    const Copies *layers[art::kLayers], *labels[gripicon::kLabels];
    for (int i = 0; i < art::kLayers; ++i)
        layers[i] = &g_layerPixels[i];
    for (int i = 0; i < gripicon::kLabels; ++i)
        labels[i] = &g_labelPixels[i];
    if (FAILED(device->CreateVertexShader(g_vsCode->GetBufferPointer(), g_vsCode->GetBufferSize(), nullptr, &g_vs)) ||
        FAILED(device->CreatePixelShader(g_psCode->GetBufferPointer(), g_psCode->GetBufferSize(), nullptr, &g_ps)) ||
        FAILED(device->CreatePixelShader(g_maskCode->GetBufferPointer(), g_maskCode->GetBufferSize(), nullptr, &g_maskPs)))
        return false;
    g_layers = Texture(device, art::kLayer, art::kLayer, layers, art::kLayers);
    g_labels = Texture(device, art::kLabelW, art::kLabelH, labels, gripicon::kLabels);
    D3D11_SAMPLER_DESC s{};
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    s.MaxAnisotropy = 1, s.ComparisonFunc = D3D11_COMPARISON_NEVER, s.MaxLOD = D3D11_FLOAT32_MAX;
    D3D11_BLEND_DESC b{};
    b.RenderTarget[0].BlendEnable = TRUE;
    b.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE, b.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    b.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO, b.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    b.RenderTarget[0].BlendOp = b.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    b.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    D3D11_BLEND_DESC n{};
    n.RenderTarget[0].SrcBlend = n.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    n.RenderTarget[0].DestBlend = n.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    n.RenderTarget[0].BlendOp = n.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    n.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_DEPTH_STENCIL_DESC d{};
    d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO, d.DepthFunc = D3D11_COMPARISON_ALWAYS;
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE;
    D3D11_BUFFER_DESC c{};
    c.ByteWidth = sizeof(Constants), c.Usage = D3D11_USAGE_DEFAULT, c.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    return g_layers && g_labels && SUCCEEDED(device->CreateSamplerState(&s, &g_sampler)) && SUCCEEDED(device->CreateBlendState(&b, &g_blend)) &&
           SUCCEEDED(device->CreateBlendState(&n, &g_noBlend)) && SUCCEEDED(device->CreateDepthStencilState(&d, &g_depthOff)) &&
           SUCCEEDED(device->CreateRasterizerState(&r, &g_raster)) && SUCCEEDED(device->CreateBuffer(&c, nullptr, &g_buffer));
}

// What the drawing changes of the game's state, taken as it begins and put back as it was at its end.
struct Kept {
    static constexpr UINT kViews = 5, kPorts = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE, kTargets = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
    ID3D11DeviceContext* ctx;
    ID3D11DeviceContext1* ctx1 = nullptr;
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    struct Bound {
        ID3D11Buffer* buffer = nullptr;
        UINT first = 0, count = 0;
    } bound[2];
    ID3D11ShaderResourceView* views[kViews] = {};
    ID3D11SamplerState* sampler = nullptr;
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT sampleMask = 0, ref = 0, ports = kPorts, cuts = kPorts;
    ID3D11DepthStencilState* depth = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    D3D11_VIEWPORT port[kPorts] = {};
    D3D11_RECT cut[kPorts] = {};
    ID3D11RenderTargetView* targets[kTargets] = {};
    ID3D11DepthStencilView* dsv = nullptr;

    explicit Kept(ID3D11DeviceContext* c) : ctx(c) {
        if (FAILED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))))
            ctx1 = nullptr;
        ctx->IAGetInputLayout(&layout);
        ctx->IAGetPrimitiveTopology(&topology);
        ctx->VSGetShader(&vs, nullptr, nullptr);
        ctx->PSGetShader(&ps, nullptr, nullptr);
        ctx->GSGetShader(&gs, nullptr, nullptr);
        ctx->HSGetShader(&hs, nullptr, nullptr);
        ctx->DSGetShader(&ds, nullptr, nullptr);
        if (ctx1) {  // (a part of a buffer bound: put back as that part)
            ctx1->VSGetConstantBuffers1(0, 1, &bound[0].buffer, &bound[0].first, &bound[0].count);
            ctx1->PSGetConstantBuffers1(0, 1, &bound[1].buffer, &bound[1].first, &bound[1].count);
        } else {
            ctx->VSGetConstantBuffers(0, 1, &bound[0].buffer);
            ctx->PSGetConstantBuffers(0, 1, &bound[1].buffer);
        }
        ctx->PSGetShaderResources(0, kViews, views);
        ctx->PSGetSamplers(0, 1, &sampler);
        ctx->OMGetBlendState(&blend, factor, &sampleMask);
        ctx->OMGetDepthStencilState(&depth, &ref);
        ctx->RSGetState(&raster);
        ctx->RSGetViewports(&ports, port);
        ctx->RSGetScissorRects(&cuts, cut);
        ctx->OMGetRenderTargets(kTargets, targets, &dsv);
    }
    ~Kept() {
        ID3D11ShaderResourceView* const none[kViews] = {};
        ctx->PSSetShaderResources(0, kViews, none);
        ctx->OMSetRenderTargets(kTargets, targets, dsv);
        ctx->IASetInputLayout(layout);
        ctx->IASetPrimitiveTopology(topology);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        ctx->GSSetShader(gs, nullptr, 0);
        ctx->HSSetShader(hs, nullptr, 0);
        ctx->DSSetShader(ds, nullptr, 0);
        for (int i = 0; i < 2; ++i) {
            Bound& b = bound[i];
            bool part = false;
            if (b.buffer && ctx1) {
                D3D11_BUFFER_DESC d;
                b.buffer->GetDesc(&d);
                part = b.first != 0 || (b.count != 0 && b.count * 16 < d.ByteWidth);
            }
            if (part)
                i ? ctx1->PSSetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.count) : ctx1->VSSetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.count);
            else
                i ? ctx->PSSetConstantBuffers(0, 1, &b.buffer) : ctx->VSSetConstantBuffers(0, 1, &b.buffer);
            Let(b.buffer);
        }
        ctx->PSSetShaderResources(0, kViews, views);
        ctx->PSSetSamplers(0, 1, &sampler);
        ctx->OMSetBlendState(blend, factor, sampleMask);
        ctx->OMSetDepthStencilState(depth, ref);
        ctx->RSSetState(raster);
        ctx->RSSetViewports(ports, ports ? port : nullptr);
        ctx->RSSetScissorRects(cuts, cuts ? cut : nullptr);
        Let(ctx1), Let(layout), Let(vs), Let(ps), Let(gs), Let(hs), Let(ds), Let(sampler), Let(blend), Let(depth), Let(raster), Let(dsv);
        for (auto& v : views)
            Let(v);
        for (auto& t : targets)
            Let(t);
    }
    Kept(const Kept&) = delete;
    Kept& operator=(const Kept&) = delete;
};

void Common(ID3D11DeviceContext* ctx, ID3D11PixelShader* ps, ID3D11BlendState* blend, ID3D11RenderTargetView* target) {
    ID3D11ShaderResourceView* const none[Kept::kViews] = {};
    ctx->PSSetShaderResources(0, Kept::kViews, none);
    ctx->OMSetRenderTargets(1, &target, nullptr);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ctx->VSSetShader(g_vs, nullptr, 0);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->GSSetShader(nullptr, nullptr, 0);
    ctx->HSSetShader(nullptr, nullptr, 0);
    ctx->DSSetShader(nullptr, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &g_buffer);
    ctx->PSSetConstantBuffers(0, 1, &g_buffer);
    ctx->PSSetSamplers(0, 1, &g_sampler);
    ctx->OMSetBlendState(blend, nullptr, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(g_depthOff, 0);
    ctx->RSSetState(g_raster);
}

// The words' texture for a number (held for the caller), put on the card the first time it's drawn; null: not made yet.
ID3D11ShaderResourceView* SentenceView(int number, int& w, int& h) {
    if (number < 0 || number >= kWords)
        return nullptr;
    std::lock_guard lock(g_mutex);
    Words& words = g_words[number];
    if (words.state == kPixels) {
        const Copies* one = &words.pixels;
        words.view = Texture(g_device, words.w, words.h, &one, 1);
        words.state = words.view ? kOnCard : kNone;
        words.pixels.clear();
    }
    words.used = GetTickCount64();
    w = words.w, h = words.h;
    if (words.state != kOnCard || !words.view)
        return nullptr;
    words.view->AddRef();
    return words.view;
}

}  // namespace

namespace gripicondraw {

void Start() {
    std::lock_guard lock(g_mutex);
    if (g_wake)
        return;
    g_wake = new std::condition_variable;
    std::thread(Work).detach();
}

float g_shade = 1.0f;

bool Ready(ID3D11Device* device, const char** why) {
    if (why)
        *why = nullptr;
    if (!device || !g_made.load(std::memory_order_acquire))
        return false;
    if (g_device != device) {
        Drop();
        g_device = device;
    }
    if (!g_ready && !g_failed) {
        g_failed = !g_error.empty() || !Make(device);
        g_ready = !g_failed;
        if (g_failed && g_error.empty())
            g_error = "a texture, shader or state of it couldn't be made";
    }
    if (why && g_failed)
        *why = g_error.c_str();
    return g_ready;
}

int Sentence(const wchar_t* words) {
    if (!words || !*words)
        return -1;
    std::lock_guard lock(g_mutex);
    int free = -1;
    for (int i = 0; i < kWords; ++i) {
        if (g_words[i].state != kFree && g_words[i].text == words) {
            g_words[i].used = GetTickCount64();
            return i;
        }
        if (free < 0 && g_words[i].state == kFree)
            free = i;
    }
    if (free < 0)
        return -1;  // (more than this many in a minute: none of the game's levels; the icon stands without them)
    Words& w = g_words[free];
    w = Words{};
    w.text = words, w.state = kAsked, w.used = GetTickCount64();
    if (g_wake)
        g_wake->notify_one();
    return free;
}

bool Mask(ID3D11DeviceContext* ctx, int eye, const Item* items, int count, ID3D11Texture2D* depth, float nearPlane, float k, float hands) {
    if (!g_ready || !ctx || !depth || eye < 0 || eye > 1)
        return false;
    D3D11_TEXTURE2D_DESC d;
    depth->GetDesc(&d);
    const bool wide = d.Format == DXGI_FORMAT_R32G8X24_TYPELESS, narrow = d.Format == DXGI_FORMAT_R24G8_TYPELESS, plain = d.Format == DXGI_FORMAT_R32_TYPELESS;
    if ((!wide && !narrow && !plain) || !(d.BindFlags & D3D11_BIND_SHADER_RESOURCE) || d.SampleDesc.Count != 1 || d.ArraySize != 1 || d.Width < 64)
        return false;
    if (g_depth != depth) {
        Let(g_depthView), Let(g_marksView);
        g_depth = nullptr;
        D3D11_SHADER_RESOURCE_VIEW_DESC v{};
        v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        v.Texture2D.MipLevels = 1;
        v.Format = wide ? DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : narrow ? DXGI_FORMAT_R24_UNORM_X8_TYPELESS : DXGI_FORMAT_R32_FLOAT;
        if (FAILED(g_device->CreateShaderResourceView(depth, &v, &g_depthView)) || !g_depthView)
            return false;
        v.Format = wide ? DXGI_FORMAT_X32_TYPELESS_G8X24_UINT : DXGI_FORMAT_X24_TYPELESS_G8_UINT;
        if (!plain && FAILED(g_device->CreateShaderResourceView(depth, &v, &g_marksView)))
            g_marksView = nullptr;
        g_depth = depth;
    }
    Masked& m = g_masks[eye];
    const UINT side = d.Width / 2;
    if (m.side != side) {
        Let(m.view), Let(m.target);
        m.side = side;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = t.Height = side, t.MipLevels = t.ArraySize = 1, t.Format = DXGI_FORMAT_R8_UNORM, t.SampleDesc.Count = 1;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D* texture = nullptr;
        if (SUCCEEDED(g_device->CreateTexture2D(&t, nullptr, &texture)) && texture) {
            g_device->CreateShaderResourceView(texture, nullptr, &m.view);
            g_device->CreateRenderTargetView(texture, nullptr, &m.target);
        }
        Let(texture);
    }
    if (!m.view || !m.target)
        return false;
    const Kept kept(ctx);
    Common(ctx, g_maskPs, g_noBlend, m.target);
    const D3D11_VIEWPORT port{0, 0, static_cast<float>(side), static_cast<float>(side), 0, 1};
    ctx->RSSetViewports(1, &port);
    ID3D11ShaderResourceView* const views[Kept::kViews] = {nullptr, nullptr, nullptr, g_depthView, g_marksView};
    ctx->PSSetShaderResources(0, Kept::kViews, views);
    for (int i = 0; i < count; ++i) {
        if (!items[i].in[eye] || !(items[i].look.alpha > 0.0f))
            continue;
        Constants c{};
        std::memcpy(c.corners, items[i].corners[eye], sizeof(c.corners));
        std::memcpy(c.box, kBox, sizeof(c.box));
        c.depthed[0] = nearPlane, c.depthed[1] = k, c.depthed[2] = hands;
        for (const auto& corner : items[i].corners[eye])
            c.depthed[3] += 0.25f * corner[3];
        ctx->UpdateSubresource(g_buffer, 0, nullptr, &c, 0, 0);
        ctx->Draw(4, 0);
    }
    m.made = true;
    return true;
}

int Masks() { return (g_masks[0].made ? 1 : 0) + (g_masks[1].made ? 1 : 0); }

void Draw(ID3D11DeviceContext* ctx, ID3D11Texture2D* window, const Item* items, int count) {
    const bool masked[2] = {g_masks[0].made, g_masks[1].made};
    g_masks[0].made = g_masks[1].made = false;
    if (!g_ready || !ctx || !window || count <= 0)
        return;
    D3D11_TEXTURE2D_DESC d;
    window->GetDesc(&d);
    ID3D11RenderTargetView* target = nullptr;
    if (d.Width != 2 * d.Height || d.SampleDesc.Count != 1 || !(d.BindFlags & D3D11_BIND_RENDER_TARGET) ||
        FAILED(g_device->CreateRenderTargetView(window, nullptr, &target)) || !target)
        return;
    const bool linear = d.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_R16G16B16A16_FLOAT;
    {
        const Kept kept(ctx);
        Common(ctx, g_ps, g_blend, target);
        const float side = static_cast<float>(d.Height);
        for (int i = 0; i < count; ++i) {
            const Item& item = items[i];
            if (!(item.look.alpha > 0.0f))
                continue;
            int w = 0, h = 0;
            ID3D11ShaderResourceView* sentence = item.sentenceShare > 0.0f ? SentenceView(item.sentence, w, h) : nullptr;
            const bool trigger = item.button == gripicon::Button::kTrigger, tap = item.kind == gripicon::Kind::kTap;
            const float down = gripicon::LabelDown(item.kind);
            const float fit = w > 0 ? (std::min)(1.0f, 640.0f * art::kPerUnit / w) : 1.0f;  // (a long one drawn smaller: within the icon's own piece)
            for (int eye = 0; eye < 2; ++eye) {
                if (!item.in[eye])
                    continue;
                const gripicon::Look& l = item.look;
                Constants c = {{},
                               {kBox[0], kBox[1], kBox[2], kBox[3]},
                               {l.alpha, l.lit, l.bright, l.arc},
                               {l.tap, l.end, trigger ? 1.0f : 0.0f, tap ? 1.0f : 0.0f},
                               {trigger ? art::kTriggerArrow[0] : 0.0f, trigger ? art::kTriggerArrow[1] : 0.0f, art::kSecondArrow[0], art::kSecondArrow[1]},
                               {static_cast<float>(gripicon::LabelOf(item.button, item.kind)), down, 0.5f * art::kLabelW / art::kPerUnit,
                                0.5f * art::kLabelH / art::kPerUnit},
                               {sentence ? item.sentenceShare : 0.0f, down + gripicon::kSentenceUnder, (std::max)(1.0f, 0.5f * w * fit / art::kPerUnit),
                                (std::max)(1.0f, 0.5f * h * fit / art::kPerUnit)},
                               {masked[eye] ? 1.0f : 0.0f, 1.0f / side, eye * side, linear ? 1.0f : 0.0f},
                               {0.0f, 0.0f, 0.0f, g_shade}};
                std::memcpy(c.corners, item.corners[eye], sizeof(c.corners));
                ctx->UpdateSubresource(g_buffer, 0, nullptr, &c, 0, 0);
                const D3D11_VIEWPORT port{eye * side, 0, side, side, 0, 1};
                ctx->RSSetViewports(1, &port);
                ID3D11ShaderResourceView* const views[Kept::kViews] = {g_layers, g_labels, sentence, masked[eye] ? g_masks[eye].view : nullptr};
                ctx->PSSetShaderResources(0, Kept::kViews, views);
                ctx->Draw(4, 0);
            }
            Let(sentence);
        }
    }
    Let(target);
    static ULONGLONG s_looked = 0;
    if (const ULONGLONG now = GetTickCount64(); now - s_looked > 5000)
        s_looked = now, Tidy(now);
}

void Keep(int number, unsigned long long now) {
    if (number < 0 || number >= kWords)
        return;
    std::lock_guard lock(g_mutex);
    g_words[number].used = now;
}

void Tidy(unsigned long long now) {
    std::lock_guard lock(g_mutex);
    for (Words& w : g_words)
        if (w.state != kFree && w.state != kAsked && now > w.used + 60000) {
            Let(w.view);
            w = Words{};
        }
}

void Release() { Drop(); }

}  // namespace gripicondraw
