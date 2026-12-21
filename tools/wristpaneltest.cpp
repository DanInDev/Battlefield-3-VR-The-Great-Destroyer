// The ammo counter and the wrist panels' places without the game (src/wristpanel.*, issue #59): the counter drawn into the mod's own small
// texture on a software graphics card (WARP, as eyefxtest s3/s4) and read back, the panels placed on the forearms as BF4-VR's forearm minimap
// (src/xr/theater.cpp, hud_layout::on_body: 12 cm along the arm, 3 cm round it, 12 cm wide, turned to the eyes). Each check prints PASS,
// FAIL or SKIP (no WARP here); the exit code is the number failed.
//   1  the glyphs: each digit's seven strokes lit as a digit should be (read from the atlas at each stroke's middle), "/" its own, the grenade's
//      mark no digit (a ring and its neck); both sizes
//   2  the layout (BF3's readout, #92): "27" big over "/120" small (27 loaded, 120 spare rounds), centred; 0, 100, the clamp; the
//      grenades' third line ("o2", red at none, none when not told)
//   3  the counter on WARP: drawn and read back pixel by pixel against the atlas composited by hand (within 2 of 255 a channel); "27" and
//      "/120" read back stroke by stroke as those digits; the colour (pale cyan-white, orange at a third, red empty)
//   4  nothing known: nothing drawn (every pixel see-through); the state the test bound before is as it was after
//   5  the place: the panel's corners for a known forearm and eyes within 1 mm of the corners worked out here; it faces the eyes; the minimap
//      on the left forearm, the counter on the right; mirrored left-handed (the panels on the other arms, the mirror image); the magazine's card
//      5 cm off its point towards the eyes; the brow's objectives ahead of a turned head
// Usage: wristpaneltest

#include <d3d11.h>
#include <d3dcompiler.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../src/wristpanel.h"

namespace {

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}
void Skip(const char* what) { printf("  SKIP  %s\n", what); }

// Which of a digit's strokes a reader expects lit: a top, b upper right, c lower right, d bottom, e lower left, f upper left, g middle.
const char* kLit[10] = {"abcdef", "bc", "abdeg", "abcdg", "bcfg", "acdfg", "acdefg", "abc", "abcdefg", "abcdfg"};

// A stroke's middle in a cell (fractions of its width and height): where only that stroke passes.
void StrokeMiddle(char s, float& u, float& v) {
    const float x0 = wristpanel::kStrokeLeft, x1 = wristpanel::kStrokeRight, y0 = wristpanel::kStrokeTop, ym = 0.5f, y1 = wristpanel::kStrokeBottom;
    switch (s) {
    case 'a': u = 0.5f, v = y0; break;
    case 'b': u = x1, v = (y0 + ym) / 2; break;
    case 'c': u = x1, v = (ym + y1) / 2; break;
    case 'd': u = 0.5f, v = y1; break;
    case 'e': u = x0, v = (ym + y1) / 2; break;
    case 'f': u = x0, v = (y0 + ym) / 2; break;
    default: u = 0.5f, v = ym; break;
    }
}

// The glyph read from a coverage function at its strokes' middles: the digit whose lit strokes match exactly, '/' for the slash, '?' else.
template <class Cover>
char ReadGlyph(Cover cover, int w, int h) {
    char lit[8] = {};
    int n = 0;
    for (char s = 'a'; s <= 'g'; ++s) {
        float u, v;
        StrokeMiddle(s, u, v);
        const float c = cover(static_cast<int>(u * w), static_cast<int>(v * h));
        if (c > 0.7f)
            lit[n++] = s;
        else if (c > 0.3f)
            return '?';  // half lit: not a clean stroke
    }
    for (int d = 0; d < 10; ++d)
        if (std::strcmp(lit, kLit[d]) == 0)
            return static_cast<char>('0' + d);
    // The slash: lit at the cell's middle, not at its top or bottom strokes' middles (none of those lit above).
    if (n == 1 && lit[0] == 'g')
        return '/';
    return '?';
}

void Glyphs(const std::vector<unsigned char>& atlas) {
    printf("1  the glyphs\n");
    using namespace wristpanel;
    Check(static_cast<int>(atlas.size()) == kAtlasWidth * kAtlasHeight, "the atlas %d x %d", kAtlasWidth, kAtlasHeight);
    for (int size = 0; size < 2; ++size) {
        const int w = size == 0 ? kBigWidth : kSmallWidth, h = size == 0 ? kBigHeight : kSmallHeight, top = size == 0 ? 0 : kBigHeight;
        char read[kGlyphs + 1] = {};
        for (int g = 0; g < kGlyphs; ++g)
            read[g] = ReadGlyph([&](int x, int y) { return atlas[(top + y) * kAtlasWidth + g * w + x] / 255.0f; }, w, h);
        Check(std::strcmp(read, "0123456789/?") == 0, "the %s glyphs read back as \"%s\" (the grenade's mark no digit)", size == 0 ? "big" : "small", read);
        // The grenade's mark: inked (its ring and neck), its middle clear (a body, not a blob), unlike any other glyph's cell.
        auto at = [&](float u, float v) { return atlas[(top + static_cast<int>(v * h)) * kAtlasWidth + kGrenade * w + static_cast<int>(u * w)] / 255.0f; };
        int inked = 0;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                inked += atlas[(top + y) * kAtlasWidth + kGrenade * w + x] > 128;
        Check(inked > w * h / 10 && at(0.5f, 0.6f) < 0.1f && at(0.5f, 0.27f) > 0.5f, "the %s grenade's mark: %d px inked, its middle clear, its neck inked",
              size == 0 ? "big" : "small", inked);
    }
}

void Layouts() {
    printf("2  the layout\n");
    using namespace wristpanel;
    Counts c{true, 27, 120, 30};
    Layout l = LayoutFor(c);
    char big[8] = {}, under[8] = {};
    int nb = 0, ns = 0;
    for (int i = 0; i < l.count; ++i)
        (l.glyph[i].big ? big[nb++] : under[ns++]) = GlyphChar(l.glyph[i].glyph);
    Check(std::strcmp(big, "27") == 0 && std::strcmp(under, "/120") == 0, "27 loaded, 120 spare rounds (BF3's readout): \"%s\" over \"%s\"", big, under);
    const Glyph& first = l.glyph[0];
    Check(first.big && first.x == (kPanelWidth - 2 * kBigWidth) / 2 && l.glyph[2].x == (kPanelWidth - 4 * kSmallWidth) / 2 &&
              l.glyph[2].y > first.y + kBigHeight,
          "centred, the small line under the big (x %d and %d, y %d and %d)", first.x, l.glyph[2].x, first.y, l.glyph[2].y);
    l = LayoutFor({true, 0, 0, 30});
    Check(l.count == 1 + 2 && GlyphChar(l.glyph[0].glyph) == '0' && GlyphChar(l.glyph[1].glyph) == '/' && GlyphChar(l.glyph[2].glyph) == '0',
          "empty, nothing spare: \"0\" over \"/0\"");
    l = LayoutFor({true, 100, 200, 100});
    Check(l.count == 3 + 4, "a belt of 100 and 200 spare: \"100\" over \"/200\"");
    l = LayoutFor({true, 5000, 99999, 1});
    Check(l.count == 3 + 4 && GlyphChar(l.glyph[0].glyph) == '9' && GlyphChar(l.glyph[3].glyph) == '/' && GlyphChar(l.glyph[6].glyph) == '9',
          "past three digits: 999 over \"/999\"");
    Check(LayoutFor({true, 31, 61, 30}).glyph[3].glyph == 6, "61 spare: \"/61\"");
    Check(LayoutFor({false, 27, 120, 30}).count == 0 && LayoutFor({true, 27, 120, 0}).count == 0, "nothing known, or no magazine size: nothing laid out");
    // The grenades' line (the magazine glance's card, 2026-12-05): under the magazines, centred, its own colour; red at none; not told, no line.
    c.grenades = 2;
    l = LayoutFor(c);
    char third[8] = {};
    int nt = 0, thirdY = -1;
    for (int i = 0; i < l.count; ++i)
        if (l.glyph[i].y == kGrenadeTop)
            third[nt++] = GlyphChar(l.glyph[i].glyph), thirdY = l.glyph[i].y;
    Check(std::strcmp(third, "o2") == 0 && l.count == 2 + 4 + 2 && thirdY >= kSmallTop + kSmallHeight && thirdY + kSmallHeight <= kPanelHeight,
          "two grenades: a third line \"%s\" under the magazines, inside the panel (y %d)", third, thirdY);
    c.grenades = 0;
    l = LayoutFor(c);
    Check(l.count == 8 && l.glyph[7].ink == kInkEmpty && GlyphChar(l.glyph[7].glyph) == '0', "no grenades left: \"o0\" in red");
    Check(LayoutFor({true, 27, 120, 30}).count == 6, "the grenades not told: no third line");
    l = LayoutFor({true, 999, 99999, 999, 150});
    Check(l.count == 3 + 4 + 3 && l.count <= static_cast<int>(sizeof(l.glyph) / sizeof(l.glyph[0])), "the most glyphs: 999 over /999, 99 grenades (%d)", l.count);
    Check(InkFor(30, 30) == kInkFull && InkFor(10, 30) == kInkLow && InkFor(11, 30) == kInkFull && InkFor(0, 30) == kInkEmpty,
          "white, amber at a third or less, red empty");
}

struct Device {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ~Device() {
        if (ctx)
            ctx->Release();
        if (device)
            device->Release();
    }
};

// The test's own shaders of all five stages, an input layout and a vertex buffer: state for Draw to put back (check 4).
constexpr char kStateShaders[] = R"(
struct CP { float4 p : POSITION; };
struct PC { float e[3] : SV_TessFactor; float i : SV_InsideTessFactor; };
float4 Vs(float4 p : POSITION) : SV_Position { return p; }
float4 Ps(float4 p : SV_Position) : SV_Target { return float4(1, 0, 0, 1); }
[maxvertexcount(3)] void Gs(triangle CP i[3], inout TriangleStream<CP> s) { s.Append(i[0]); s.Append(i[1]); s.Append(i[2]); }
PC Pc(InputPatch<CP, 3> ip) { PC o; o.e[0] = 1; o.e[1] = 1; o.e[2] = 1; o.i = 1; return o; }
[domain("tri")] [partitioning("integer")] [outputtopology("triangle_cw")] [outputcontrolpoints(3)] [patchconstantfunc("Pc")]
CP Hs(InputPatch<CP, 3> ip, uint i : SV_OutputControlPointID) { return ip[i]; }
[domain("tri")] float4 Ds(PC pc, float3 w : SV_DomainLocation, const OutputPatch<CP, 3> op) : SV_Position { return op[0].p * w.x + op[1].p * w.y + op[2].p * w.z; }
)";
struct StateShaders {
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Buffer* vb = nullptr;
    static ID3DBlob* Compile(const char* entry, const char* target) {
        ID3DBlob* code = nullptr;
        ID3DBlob* err = nullptr;
        if (FAILED(D3DCompile(kStateShaders, sizeof(kStateShaders) - 1, "state", nullptr, nullptr, entry, target, 0, 0, &code, &err))) {
            if (err)
                printf("  shader %s: %s\n", entry, static_cast<const char*>(err->GetBufferPointer()));
        }
        if (err)
            err->Release();
        return code;
    }
    bool Make(ID3D11Device* d) {
        ID3DBlob* b[5] = {Compile("Vs", "vs_5_0"), Compile("Ps", "ps_5_0"), Compile("Gs", "gs_5_0"), Compile("Hs", "hs_5_0"), Compile("Ds", "ds_5_0")};
        bool ok = true;
        for (ID3DBlob* x : b)
            ok = ok && x;
        if (ok) {
            d->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &vs);
            d->CreatePixelShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &ps);
            d->CreateGeometryShader(b[2]->GetBufferPointer(), b[2]->GetBufferSize(), nullptr, &gs);
            d->CreateHullShader(b[3]->GetBufferPointer(), b[3]->GetBufferSize(), nullptr, &hs);
            d->CreateDomainShader(b[4]->GetBufferPointer(), b[4]->GetBufferSize(), nullptr, &ds);
            const D3D11_INPUT_ELEMENT_DESC e{"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0};
            d->CreateInputLayout(&e, 1, b[0]->GetBufferPointer(), b[0]->GetBufferSize(), &layout);
            D3D11_BUFFER_DESC bd{64, D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
            d->CreateBuffer(&bd, nullptr, &vb);
        }
        for (ID3DBlob* x : b)
            if (x)
                x->Release();
        return vs && ps && gs && hs && ds && layout && vb;
    }
    void Release() {
        for (IUnknown* u : {static_cast<IUnknown*>(vs), static_cast<IUnknown*>(ps), static_cast<IUnknown*>(gs), static_cast<IUnknown*>(hs),
                            static_cast<IUnknown*>(ds), static_cast<IUnknown*>(layout), static_cast<IUnknown*>(vb)})
            if (u)
                u->Release();
    }
};
// What's bound on a context, as check 4 looks at it after Draw.
struct Bound {
    ID3D11RenderTargetView* rtv = nullptr;
    UINT viewports = 1;
    D3D11_VIEWPORT vp{};
    ID3D11BlendState* blend = nullptr;
    float factor[4] = {};
    UINT mask = 0;
    ID3D11ShaderResourceView* srv = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology{};
    ID3D11RasterizerState* rs = nullptr;
    ID3D11DepthStencilState* ds = nullptr;
    UINT stencilRef = 0;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* dsh = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Buffer* vb = nullptr;
    UINT stride = 0, offset = 0;
    void Take(ID3D11DeviceContext* c) {
        c->OMGetRenderTargets(1, &rtv, nullptr);
        c->RSGetViewports(&viewports, &vp);
        c->OMGetBlendState(&blend, factor, &mask);
        c->PSGetShaderResources(0, 1, &srv);
        c->IAGetPrimitiveTopology(&topology);
        c->RSGetState(&rs);
        c->OMGetDepthStencilState(&ds, &stencilRef);
        c->VSGetShader(&vs, nullptr, nullptr);
        c->PSGetShader(&ps, nullptr, nullptr);
        c->GSGetShader(&gs, nullptr, nullptr);
        c->HSGetShader(&hs, nullptr, nullptr);
        c->DSGetShader(&dsh, nullptr, nullptr);
        c->IAGetInputLayout(&layout);
        c->IAGetVertexBuffers(0, 1, &vb, &stride, &offset);
    }
    void Release() {
        for (IUnknown* u : {static_cast<IUnknown*>(rtv), static_cast<IUnknown*>(blend), static_cast<IUnknown*>(srv), static_cast<IUnknown*>(rs),
                            static_cast<IUnknown*>(ds), static_cast<IUnknown*>(vs), static_cast<IUnknown*>(ps), static_cast<IUnknown*>(gs),
                            static_cast<IUnknown*>(hs), static_cast<IUnknown*>(dsh), static_cast<IUnknown*>(layout), static_cast<IUnknown*>(vb)})
            if (u)
                u->Release();
    }
};

// The texture's pixels (RGBA8, premultiplied) through a staging copy.
bool ReadBack(ID3D11Device* device, ID3D11DeviceContext* ctx, ID3D11Texture2D* tex, std::vector<unsigned char>& rgba) {
    D3D11_TEXTURE2D_DESC d;
    tex->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = 0;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    d.MiscFlags = 0;
    ID3D11Texture2D* staging = nullptr;
    if (FAILED(device->CreateTexture2D(&d, nullptr, &staging)))
        return false;
    ctx->CopyResource(staging, tex);
    D3D11_MAPPED_SUBRESOURCE m;
    const bool ok = SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m));
    if (ok) {
        rgba.resize(static_cast<size_t>(d.Width) * d.Height * 4);
        for (UINT y = 0; y < d.Height; ++y)
            std::memcpy(&rgba[y * d.Width * 4], static_cast<const unsigned char*>(m.pData) + y * m.RowPitch, d.Width * 4);
        ctx->Unmap(staging, 0);
    }
    staging->Release();
    return ok;
}

void OnWarp() {
    printf("3  the counter on WARP\n");
    using namespace wristpanel;
    Device dev;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &dev.device, nullptr, &dev.ctx))) {
        Skip("no software graphics card (WARP) here");
        return;
    }
    Counter counter;
    Check(counter.Init(dev.device), "made: its texture, the atlas, the shaders");
    const Counts c{true, 27, 120, 30};
    Check(counter.Draw(dev.ctx, c), "drawn");
    std::vector<unsigned char> got, want;
    Check(ReadBack(dev.device, dev.ctx, counter.Texture(), got), "read back");
    Composite(c, want);
    int worst = 0, wx = 0, wy = 0, inked = 0;
    for (int i = 0; i < kPanelWidth * kPanelHeight * 4 && got.size() == want.size(); ++i) {
        const int d = std::abs(got[i] - want[i]);
        if (d > worst)
            worst = d, wx = (i / 4) % kPanelWidth, wy = (i / 4) / kPanelWidth;
        inked += i % 4 == 3 && got[i] > 250;
    }
    Check(got.size() == want.size() && worst <= 2, "pixel by pixel against the atlas composited by hand: off by %d at most (at %d,%d)", worst, wx, wy);
    Check(inked > 100, "%d pixels fully inked", inked);
    // The digits read from the picture itself, stroke by stroke: ink is where the pixel is brighter than the card.
    const Layout l = LayoutFor(c);
    char big[8] = {}, under[8] = {};
    int nb = 0, ns = 0;
    for (int i = 0; i < l.count; ++i) {
        const Glyph& g = l.glyph[i];
        const int w = g.big ? kBigWidth : kSmallWidth, h = g.big ? kBigHeight : kSmallHeight;
        const char ch = ReadGlyph(
            [&](int x, int y) {
                const unsigned char* p = &got[((g.y + y) * kPanelWidth + g.x + x) * 4];
                return (p[1] - kCard[1]) / static_cast<float>(255 - kCard[1]);  // (green: white and amber both bright in it, the card dark)
            },
            w, h);
        (g.big ? big[nb++] : under[ns++]) = ch;
    }
    Check(std::strcmp(big, "27") == 0 && std::strcmp(under, "/120") == 0, "read from the picture: \"%s\" over \"%s\"", big, under);
    const unsigned char* corner = &got[0];
    Check(corner[0] == kCard[0] && corner[1] == kCard[1] && corner[2] == kCard[2] && corner[3] == kCard[3], "the card's corner: %d %d %d %d", corner[0],
          corner[1], corner[2], corner[3]);
    // Amber at a third: a stroke's middle of the first digit in the ink's colour.
    Check(counter.Draw(dev.ctx, {true, 9, 60, 30}) && ReadBack(dev.device, dev.ctx, counter.Texture(), got), "9 of 30 drawn");
    const Layout low = LayoutFor({true, 9, 60, 30});
    float u, v;
    StrokeMiddle('a', u, v);
    const unsigned char* p = &got[((low.glyph[0].y + static_cast<int>(v * kBigHeight)) * kPanelWidth + low.glyph[0].x + static_cast<int>(u * kBigWidth)) * 4];
    Check(std::abs(p[0] - kInkLow[0]) <= 3 && std::abs(p[1] - kInkLow[1]) <= 3 && std::abs(p[2] - kInkLow[2]) <= 3, "the 9's top stroke amber: %d %d %d",
          p[0], p[1], p[2]);

    printf("4  nothing known, and the state put back\n");
    // The test's own state, as the game's would be: a render target, a viewport, a blend state, a shader resource.
    D3D11_TEXTURE2D_DESC td{};
    td.Width = td.Height = 8;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* mine = nullptr;
    ID3D11RenderTargetView* myRtv = nullptr;
    ID3D11ShaderResourceView* mySrv = nullptr;
    ID3D11BlendState* myBlend = nullptr;
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED;
    dev.device->CreateTexture2D(&td, nullptr, &mine);
    dev.device->CreateRenderTargetView(mine, nullptr, &myRtv);
    dev.device->CreateShaderResourceView(mine, nullptr, &mySrv);
    dev.device->CreateBlendState(&bd, &myBlend);
    ID3D11Texture2D* other = nullptr;
    ID3D11ShaderResourceView* otherSrv = nullptr;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    dev.device->CreateTexture2D(&td, nullptr, &other);
    dev.device->CreateShaderResourceView(other, nullptr, &otherSrv);
    dev.ctx->OMSetRenderTargets(1, &myRtv, nullptr);
    const D3D11_VIEWPORT vp{1, 2, 5, 6, 0, 1};
    dev.ctx->RSSetViewports(1, &vp);
    const float factor[4] = {0.25f, 0.5f, 0.75f, 1.0f};
    dev.ctx->OMSetBlendState(myBlend, factor, 0x0F);
    dev.ctx->PSSetShaderResources(0, 1, &otherSrv);
    dev.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
    // ... and every other state Draw binds (the verifier of f0871c8: four of its restores could go unseen): a rasterizer state, a depth-stencil state
    // and stencil reference, the five shaders, an input layout, a vertex buffer at a stride and offset of the test's own.
    ID3D11RasterizerState* myRs = nullptr;
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_WIREFRAME;
    rd.CullMode = D3D11_CULL_FRONT;
    dev.device->CreateRasterizerState(&rd, &myRs);
    ID3D11DepthStencilState* myDs = nullptr;
    D3D11_DEPTH_STENCIL_DESC dsd{};
    dsd.DepthEnable = TRUE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsd.DepthFunc = D3D11_COMPARISON_GREATER;
    dev.device->CreateDepthStencilState(&dsd, &myDs);
    StateShaders sh;
    const bool shaders = sh.Make(dev.device);
    Check(shaders, "the test's own five shaders, input layout and vertex buffer made");
    if (shaders) {
        dev.ctx->VSSetShader(sh.vs, nullptr, 0);
        dev.ctx->PSSetShader(sh.ps, nullptr, 0);
        dev.ctx->GSSetShader(sh.gs, nullptr, 0);
        dev.ctx->HSSetShader(sh.hs, nullptr, 0);
        dev.ctx->DSSetShader(sh.ds, nullptr, 0);
        dev.ctx->IASetInputLayout(sh.layout);
        const UINT myStride = 16, myOffset = 4;
        dev.ctx->IASetVertexBuffers(0, 1, &sh.vb, &myStride, &myOffset);
    }
    dev.ctx->RSSetState(myRs);
    dev.ctx->OMSetDepthStencilState(myDs, 5);

    // A full draw (every state it binds) with the test's state bound, then one with nothing known; the state looked at after both.
    Check(counter.Draw(dev.ctx, {true, 27, 120, 30}), "drawn with the test's own state bound");
    Check(counter.Draw(dev.ctx, {false, 0, 0, 0}) && ReadBack(dev.device, dev.ctx, counter.Texture(), got), "drawn with nothing known");
    bool clear = got.size() == static_cast<size_t>(kPanelWidth) * kPanelHeight * 4;
    for (unsigned char b : got)
        clear = clear && b == 0;
    Check(clear, "every pixel see-through (0 0 0 0)");

    {
        Bound after;
        after.Take(dev.ctx);
        Check(after.rtv == myRtv && after.viewports == 1 && after.vp.TopLeftX == 1 && after.vp.Width == 5 && after.blend == myBlend && after.factor[2] == 0.75f &&
                  after.mask == 0x0F && after.srv == otherSrv && after.topology == D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP,
              "the render target, viewport, blend state and factor, the pixel shader's texture and the topology as the test bound them");
        Check(after.rs == myRs && after.ds == myDs && after.stencilRef == 5, "the rasterizer state, the depth-stencil state and its stencil reference (5) as bound");
        Check(shaders && after.vs == sh.vs && after.ps == sh.ps && after.gs == sh.gs && after.hs == sh.hs && after.dsh == sh.ds,
              "the vertex, pixel, geometry, hull and domain shaders as bound");
        Check(shaders && after.layout == sh.layout && after.vb == sh.vb && after.stride == 16 && after.offset == 4,
              "the input layout and vertex buffer 0 (stride 16, offset 4) as bound");
        after.Release();
    }
    // The caller's pixel shader holding the counter's own picture (as #22 will, drawing it into the eyes): it's there again after a draw. D3D11 refuses a
    // view of a texture bound as the target, so the targets must be back before the views.
    {
        ID3D11ShaderResourceView* own = counter.View();
        dev.ctx->PSSetShaderResources(0, 1, &own);
        Check(counter.Draw(dev.ctx, {true, 27, 120, 30}), "drawn with its own picture in the caller's pixel shader");
        Bound after;
        after.Take(dev.ctx);
        Check(after.srv == own && after.rtv == myRtv, "... its own picture in the caller's pixel shader again after (%p, bound %p), the target as bound",
              static_cast<void*>(after.srv), static_cast<void*>(own));
        after.Release();
    }
    for (IUnknown* u2 : {static_cast<IUnknown*>(myRtv), static_cast<IUnknown*>(mySrv), static_cast<IUnknown*>(myBlend), static_cast<IUnknown*>(mine),
                         static_cast<IUnknown*>(otherSrv), static_cast<IUnknown*>(other), static_cast<IUnknown*>(myRs), static_cast<IUnknown*>(myDs)})
        if (u2)
            u2->Release();
    sh.Release();
    dev.ctx->ClearState();
    counter.Release();
}

using wristglance::Pose;
using wristglance::V3;

float Dist(V3 a, V3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

void Place() {
    printf("5  the place\n");
    using namespace wristpanel;
    // The right forearm held across in front of the chest: the grip at (0.15, 1.10, -0.35), the controller pointing left (turned 90 degrees about y), so
    // the elbow to the right (+x), the thumb up; the eyes at (0, 1.60, 0). A Touch grip is its aim turned 60 degrees about its own x (wristglance kToElbow).
    Pose grip;
    grip.position = {0.15f, 1.10f, -0.35f};
    const float h = 0.70710678f;
    grip.orientation = {0.5f * h, 0.8660254f * h, -0.5f * h, 0.8660254f * h};  // +90 degrees about y (+x to -z), then +60 about x
    const V3 eye{0.0f, 1.60f, 0.0f};
    const Quad q = PanelOn(grip, 1, eye, 0.75f);
    // Worked out here: the centre 12 cm towards the elbow (+x) and 3 cm round the arm (the right hand: -x of the grip, here +z).
    const V3 centre{0.15f + 0.12f, 1.10f, -0.35f + 0.03f};
    Check(Dist(q.centre, centre) < 0.001f, "the counter's centre 12 cm along the arm, 3 cm round it: (%.3f %.3f %.3f)", q.centre.x, q.centre.y, q.centre.z);
    // Turned to the eyes: z the way to them, x level (up x z), y = z x x; 12 cm wide, 9 cm high (a 0.75 shape).
    V3 z{eye.x - centre.x, eye.y - centre.y, eye.z - centre.z};
    const float zl = std::sqrt(z.x * z.x + z.y * z.y + z.z * z.z);
    z = {z.x / zl, z.y / zl, z.z / zl};
    V3 x{z.z, 0.0f, -z.x};
    const float xl = std::sqrt(x.x * x.x + x.z * x.z);
    x = {x.x / xl, 0.0f, x.z / xl};
    const V3 y{z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x};
    const float hw = 0.06f, hh = 0.045f;
    const V3 want[4] = {{centre.x - x.x * hw + y.x * hh, centre.y - x.y * hw + y.y * hh, centre.z - x.z * hw + y.z * hh},
                        {centre.x + x.x * hw + y.x * hh, centre.y + x.y * hw + y.y * hh, centre.z + x.z * hw + y.z * hh},
                        {centre.x + x.x * hw - y.x * hh, centre.y + x.y * hw - y.y * hh, centre.z + x.z * hw - y.z * hh},
                        {centre.x - x.x * hw - y.x * hh, centre.y - x.y * hw - y.y * hh, centre.z - x.z * hw - y.z * hh}};
    float worst = 0.0f;
    for (int i = 0; i < 4; ++i)
        worst = std::fmax(worst, Dist(q.corners[i], want[i]));
    Check(worst < 0.001f, "its four corners within 1 mm (%.2f mm at most)", worst * 1000.0f);
    Check(std::fabs(Dist(q.corners[0], q.corners[1]) - 0.12f) < 1e-4f && std::fabs(Dist(q.corners[1], q.corners[2]) - 0.09f) < 1e-4f,
          "12 cm wide, 9 cm high");
    // Each corner's way to the eyes: the panel's face, not its back (the normal's side), and level (its top edge horizontal).
    const V3 n{q.right.y * q.up.z - q.right.z * q.up.y, q.right.z * q.up.x - q.right.x * q.up.z, q.right.x * q.up.y - q.right.y * q.up.x};
    Check(n.x * z.x + n.y * z.y + n.z * z.z > 0.999f && std::fabs(q.corners[0].y - q.corners[1].y) < 1e-5f, "it faces the eyes, its top edge level");

    // The minimap on the left forearm (the mirror image of the right arm's pose), the counter on the right; mirrored left-handed.
    Pose left;
    left.position = {-grip.position.x, grip.position.y, grip.position.z};
    left.orientation = {grip.orientation.x, -grip.orientation.y, -grip.orientation.z, grip.orientation.w};
    const Quad map = MinimapOn(left, grip, eye, 1.0f, false);
    const Quad counterRight = CounterOn(left, grip, eye, 0.75f, false);
    Check(map.centre.x < 0.0f && counterRight.centre.x > 0.0f, "right-handed: the minimap on the left forearm (x %.3f), the counter on the right (x %.3f)",
          map.centre.x, counterRight.centre.x);
    const Quad mapLefty = MinimapOn(left, grip, eye, 1.0f, true), counterLefty = CounterOn(left, grip, eye, 0.75f, true);
    Check(mapLefty.centre.x > 0.0f && counterLefty.centre.x < 0.0f, "left-handed: the minimap on the right forearm, the counter on the left");
    // The mirror image: the left-handed counter's corners are the right-handed's mirrored in x, left and right swapped.
    const int swapped[4] = {1, 0, 3, 2};
    worst = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const V3 m{-counterRight.corners[i].x, counterRight.corners[i].y, counterRight.corners[i].z};
        worst = std::fmax(worst, Dist(counterLefty.corners[swapped[i]], m));
    }
    Check(worst < 0.001f, "the left-handed counter is the right-handed one's mirror image (%.2f mm at most)", worst * 1000.0f);

    // The readout at a magazine in hand (#92): 5 cm off the magazine's point towards the eyes, 8.5 cm wide, facing them.
    const wristglance::Config mag = wristglance::HeldMagazine(1);
    const V3 point = wristglance::detail::GlancePoint(grip, mag);
    const Quad card = AtMagazine(grip, mag, eye, 1.0f);
    const float before = Dist(point, eye), after = Dist(card.centre, eye);
    Check(std::fabs(Dist(card.centre, point) - 0.05f) < 1e-4f && std::fabs(before - after - 0.05f) < 1e-4f && std::fabs(card.width - 0.085f) < 1e-6f,
          "the magazine's card 5 cm from its point towards the eyes (%.3f m nearer), 8.5 cm wide", before - after);
    // The brow's objectives: 65 cm ahead and 8 cm up of a head turned 90 degrees left, facing it.
    Pose head;
    head.position = eye;
    head.orientation = {0.0f, h, 0.0f, h};  // the look (-z) to -x
    const Quad ahead = AheadOfHead(head, {0.0f, 0.08f, -0.65f}, 0.5f, 0.4f);
    Check(Dist(ahead.centre, {-0.65f, 1.68f, 0.0f}) < 0.001f && std::fabs(ahead.corners[0].y - ahead.corners[1].y) < 1e-5f &&
              std::fabs(Dist(ahead.corners[1], ahead.corners[2]) - 0.2f) < 1e-4f,
          "the objectives 65 cm along a look turned 90 degrees left, 8 cm up, level, 40 x 20 cm (%.3f %.3f %.3f)", ahead.centre.x, ahead.centre.y,
          ahead.centre.z);
}

}  // namespace

// The counter at a held magazine: the game's own only while the server tells no counts (#103).
void CounterSource() {
    printf("counter source (#103)\n");
    wristpanel::Counts told;
    told.known = true, told.loaded = 12, told.spare = 90, told.capacity = 30;
    Check(!wristpanel::CounterFromGame(true, told), "the server's counts told, the game's band grabbed: the mod's own card (the spare rounds the server's)");
    Check(!wristpanel::CounterFromGame(false, told), "the server's counts told, no band: the mod's own card");
    const wristpanel::Counts none;
    Check(wristpanel::CounterFromGame(true, none), "no counts told, the band grabbed: the game's own counter");
    Check(!wristpanel::CounterFromGame(false, none), "no counts, no band: not the game's");
}

int main() {
    std::vector<unsigned char> atlas;
    wristpanel::MakeAtlas(atlas);
    Glyphs(atlas);
    Layouts();
    OnWarp();
    Place();
    CounterSource();
    printf("%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
