// The overlay's routing (src/overlay.cpp, compiled into this test with the game's side stubbed: the views, the scope's picture, the camera's naming, the
// card's timing, the shaders' checksums, the log) on a software graphics card (WARP), without the game: a made-up frame of a 2000 x 1000 window (each eye
// 1000 square), drawn through overlay::Draw as the draw hooks do (a draw it doesn't take is drawn by the test, as the hook draws it), read back each frame.
//   o0  the defaults as built, nothing set: each eye its own depth of field, the HUD the same in both eyes (at infinity), the rest as before
//   o1  as before (huddepth 0, dofroute 0): the eyes' pictures in their halves; the first view's damage effect left out, the second's in both eyes; a HUD
//       piece at the same place in both; the suppression blur's composite (the window's viewport) each eye its own view's
//   o2  the depth of field by distance with an eye's viewport: with dofroute 0 (as before 2026-11-25) the left eye got the right eye's; with dofroute 1
//       each eye its own; the clear middle as before either way. A composite only one view draws in a frame: the second view's alone in both eyes as
//       before (not the right eye only), the first view's alone in the left eye, the clear middle's second alone into the right half as before; the
//       census says each
//   o3  the HUD at a depth (shift 20 px): the left eye's copy moved right, the right eye's left; nothing spilled across the middle from either edge; every
//       placed draw's scissor rectangle inside the window (rows 0..1000)
//   o4  the HUD scaled about each eye's middle (hudscale 0.5), with and without a depth
//   o5  a HUD piece reading an eye's picture: into the right half, placed there too
//   o6  the census: an effect the first view drew alone said, by its checksum; a frame with everything matched says nothing new
//   o7  fxreaders: an effect reading its view's picture with an eye's viewport: the left eye's own between the pictures, the right half only after
//   o8  fxhold: an effect only the first view draws: left out for three frames, then in both eyes, its constants as they were at its draw (the buffer
//       filled again since); its twin from the second view ends the hold
//   o9  nothing taken with one view, or while the scope's own picture is drawn
//   o11 the game's hit indicator (src/hudmarks.h) left out of both eyes by default: its own 16x16 BC3 sheet by its mark whatever its count, a bare
//       16x16 BC3 quad by its size; a bare one's 12 indices, another's marked sheet, a 16x16 BC1, a 16x32 BC3 and the HUD's other sheets drawn in
//       both eyes as before; the crosshair's 128x64 BC3 quad left out as before
//   o12 its lines: said once as the first goes (by its data), "tail" a line a draw, the second's count
//   o13 weapon.txt hitmarkers 1 keeps them in both eyes (the crosshair still out), off again they go; crosshair 1 keeps the crosshair alone
//   o13b, o14a the red arcs where a hit came from, by their own sheet's mark: out by default, "huddamage 1" keeps them; the sheet by its data
//   o14 the texture hook's marks (hudmarks::MarkOf): the game's own sheet (build\gameui, tools\gamesounds --ui hitindicator --out build\gameui; its
//       half SKIP without it) the hit indicator's by the code's hash, a padded pitch the same; other data another's; no data or another kind nothing
//   weapon.txt "hudeye 1", the HUD laid into each eye's square: its pieces drawn by indices with the viewport the draw before left, as the game draws them.
//   Each row says the same with the word off, where it must not hold (or, where nothing may change, that the two are the same picture).
//   o0h as the mod starts, no word set: on, a marker of the layout's right half in both eyes at half its window column
//   o15 a marker, a prompt straight ahead and the two corner panels at x / 2 of their window place in both eyes, to the pixel, nothing of them elsewhere
//   o16 hurt or not the same picture: a damage effect's pass (an eye's viewport) before the HUD, or in its middle, changes no pixel
//   o17 a piece cut by a scissor rectangle of the window's: cut at the same place in both eyes, odd edges outward
//   o18 masks in the stencil, one after another, and what they cut: each eye's inside its own eye's mask (a mask drawn unblended with no colour, and one
//       with no render target, too)
//   o19 a film's frame, a film's flag or not: every pixel as the game draws it, nothing taken
//   o20 the views' own passes, and a piece that reads an eye's picture: the same pictures with the word on
//   o21 two pictures that aren't both an eye's own (a loading screen's), or one view: the same pictures with the word on, and said once
//   o22 a text of 1200 indices in both eyes
//   o23 an unblended piece in both eyes, and all that comes after it
//   o24 at a depth and smaller (huddepth, hudscale): where they'd be in an eye's square, hurt or not the same picture
//   o25 the orange markers taken off in both eyes, a first long one too, the blue ones left; "orangemarkers 1" keeps them
//   o26 a dark over the whole layout darkens every pixel of both eyes once; a piece past the layout's edge stops at each eye's own
//   o27 a pause menu's layout (a dark, a list, a picture): whole, centred and alike in both eyes, the eyes' pictures behind it from an eye square or, as the
//       game draws them there, from one half its size
//   o27b the main menu reached from a mission (EXIT TO MENU leaves the VR view on; the player's soldier is gone): its list, the mission's picture and BACK whole
//       in both eyes, the views' pictures behind it from an eye square or from one half its size; no soldier changes nothing of a HUD (the 5 s after a death:
//       laying it must never go by the soldier); the flat main menu as the game starts, one view, as the game draws it
//   o28 the second's line and "tail" say what was laid: all of it unhurt, none hurt, nothing of it with the word off
//   o28b the log's line as the word goes on names all it lays, the main menu from a mission too, and the menus' mouse left where it was; said once, and once off
//   o29 the game's viewport, scissor rectangles and rasterizer state as they were after every piece above
//   o30 the window's one picture (src/streamview.cpp, compiled in) of that: the prompt straight ahead in its middle, hurt or not the same
//   o31 letters on a sheet half an eye square (1024 px with a 2048 px eye): in both eyes, not taken for a pass of the second view's
//   o32 what isn't the HUD's onto the window, left alone: a draw with no indices or with a viewport of its own (each said once), one into a picture of its own
//   o33 the frame's count of pictures (LastFramePictures: what a film and a loading screen are told by, filmwatch.h and loadeye.h) the same with the word
//       on and off: two in a level's frame, hurt or not, and over the pause menu's blur, one in a film's, none in a loading screen's, whose own pieces
//       (every one blended, the window's viewport) are drawn as the game draws them
//   o33b the pause menu's blur (LastFrameBlurred) told in the same frames with the word on and off, only while it's watched, the picture the same
//   o34 the pause menu's own orange (its header, a box's title) whole in both eyes over its blur, with the word off taken off with the markers as before; a
//       marker's orange still taken off in a death (the same blur, no soldier) and in a level's frame right after
//   o34b the main menu reached from a mission, told by src/menustate.h, alike; o34c the pause menu's picture of 2026-12-16 by its own numbers, OPTIONS and the
//       main menu, every piece whole in both eyes, and cut as it was then with nothing telling it's a menu
//   o35 the jet's target boxes (src/jethud.h LayerFor): the orange gone from where the game drew it and laid again in each eye where the game's camera saw
//       it, by its angles there, over the picture under it, a see-through one too; what isn't orange left; the word off, or no layer: as o25
//   o36-o39 weapon.txt "hudplace 1", the HUD's pieces placed one by one (src/hudplacerun.cpp): tools/overlayplace.h says them
//   o48 each eye's picture made for its own lens, straight ahead in neither's middle: what lies over the whole picture about straight ahead in both eyes and over every corner, drawn by
//       both views, by the first alone (fxhold), or with the HUD (the blood); the drops' pattern told how much bigger; the word off, the same as the game lays it
//   o49 the game's picture given another size in the middle of a frame, on a real swap chain: with the HUD begun or an effect held for the right eye it fails unless they're let go first
//       (BeforeResize), and the frames after go on; a picture still on the pipeline is taken off it and the change asked for again (resizesafe.h); held by another program's overlay that
//       lets go only once it has seen a Present again: one that only tests is made, and then it's done; the swap chain with a table of its own (owntable.h): ours called for it alone, another
//       one made later has the real Present, and it's shown, resized, asked and ended as before
//   o10 the time
// Usage: overlaytest            (the exit code is the number of failed checks)
//        overlaytest --frames   also the hash of each of o15-o34's pictures with the word off, to hold two builds of src/overlay.cpp against each other

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../src/togetherpolicy.h"
#include "../src/config.h"
#include "../src/depth3d.h"
#include "../src/god.h"
#include "loadscale.h"
#include "../src/gputime.h"
#include "../src/hudmarks.h"
#include "../src/hudplacerun.h"
#include "../src/lensround.h"
#include "../src/nametags.h"
#include "../src/owntable.h"
#include "../src/resizesafe.h"
#include "../src/jethuddraw.h"
#include "../src/menustate.h"
#include "../src/overlay.h"
#include "../src/scopeview.h"
#include "../src/shaders.h"
#include "../src/streamview.h"
#include "../src/views.h"
#include "owntime.h"

// ---- The game's side, stubbed ----
namespace test {
bool g_rightAtLeft = true;
bool g_soldier = true;  // the player's soldier in the game: none in the main menu, in a load, or for the 5 s after a death
float g_offsets[2] = {-0.032f, 0.032f};
int g_ahead = 0;  // a vehicle's ahead in the picture (camera::DrawnAhead)
float g_aheadX = 0.0f, g_aheadY = 0.0f;
float g_fov = 0.0f;  // set in main: 1250 px per unit tangent on a 1000 px eye
views::BuiltCameras g_cameras;  // the head's and the game's, while there (o37b)
bool g_haveCameras = false;
std::map<ID3D11PixelShader*, uint64_t> g_sums;
std::vector<std::string> g_log;
int g_saidTwoPictures = 0;  // how often the overlay has said it left a frame's pictures alone (o21; the log itself is emptied on the way)
}  // namespace test

namespace views {
bool RightEyeAtLeft() { return test::g_rightAtLeft; }
float EyeOffset(int eye) { return eye == 0 || eye == 1 ? test::g_offsets[eye] : 0.0f; }
float RenderedFov() { return test::g_fov; }
// Each eye's window as off-centre pictures move it (views.cpp): none here, the pictures centred (the HUD's middle then left where it was).
// (... but for o48: outward and down, a share of the picture.)
float g_movedOut = 0.0f, g_movedDown = 0.0f;
bool OffCentre(int eye, float& right, float& up) {
    right = eye ? g_movedOut : -g_movedOut, up = -g_movedDown;
    return g_movedOut != 0.0f || g_movedDown != 0.0f;
}
bool LastCameras(BuiltCameras& out) {
    out = test::g_cameras;
    return test::g_haveCameras;
}
}  // namespace views
namespace lensfitrun {
bool g_whole = true;
bool WholeAhead() { return g_whole; }
}  // namespace lensfitrun
namespace jethud {  // (the jet's back seat's: o35's alone)
bool g_haveLayer = false;
Layer g_testLayer;
bool KeepOrange() { return false; }
bool LayerReady() { return g_haveLayer; }
bool TakeLayer(Layer& out) {
    out = g_testLayer;
    return g_haveLayer;
}
float HudDepth(float otherwise) { return otherwise; }
}  // namespace jethud
namespace scopeview {
std::atomic<bool> g_drawing{false};
}
namespace god {  // (src/overlay.cpp never asks for the soldier: what must not go by it, should it ever, is o27b's)
uintptr_t PlayerClientSoldier() { return test::g_soldier ? 0x10000 : 0; }
}  // namespace god
namespace camera {
void NoteEyePicture(int) {}
int DrawnAhead(float& x, float& y) {
    x = test::g_aheadX, y = test::g_aheadY;
    return test::g_ahead;
}
}
namespace gripicon {
#ifndef THE_REAL_GRIPICON  // (tools/gripiconframetest.cpp has the mod's own)
std::atomic<bool> g_watching{false};
void EyePicture(ID3D11DeviceContext*, int) {}
#endif
}  // namespace gripicon
namespace scenebagrun {  // (the bag's dark at Fear No Evil's end: tools/scenebagtest.cpp's)
std::function<void(int)> g_laid;  // (o47)
int g_missed = 0;
void Lay(ID3D11DeviceContext*, int halves) {
    if (g_laid)
        g_laid(halves);
}
void Missed() { ++g_missed; }
}  // namespace scenebagrun
namespace vrmenu {  // (the menu's own picture, while one is up: o45)
bool g_taking = false;
int g_taken = 0;
bool Taking() { return g_taking; }
bool Take(ID3D11DeviceContext*, const std::function<void()>&) {
    g_taken += g_taking;
    return g_taking;
}
}  // namespace vrmenu
namespace gputime {
void Stamp(Mark, ID3D11DeviceContext*) {}
}
namespace config {  // (the stream view's: o30)
const Settings& Get() {
    static Settings s;
    return s;
}
Settings& Mutable() { return const_cast<Settings&>(Get()); }
}  // namespace config
namespace depth3d {
bool SaveFinalIfAsked(ID3D11Device*, ID3D11Texture2D*, const wchar_t*) { return false; }
}
namespace shaders {
uint64_t ChecksumOf(ID3D11PixelShader* ps) {
    const auto it = test::g_sums.find(ps);
    return it == test::g_sums.end() ? 0 : it->second;
}
}  // namespace shaders
namespace logx {
void Open(HMODULE) {}
void Write(const char* fmt, ...) {
    char line[2048];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    test::g_log.push_back(line);
    test::g_saidTwoPictures += std::strstr(line, "two pictures went onto the window in a frame") != nullptr;
}
}  // namespace logx

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

void Skip(const char* id, const char* what) {
    std::printf("%-4s SKIP  %s\n", id, what);
    ++g_skipped;
}

constexpr UINT kEye = 1000, kWidth = 2 * kEye;
// The HUD's share at 2 m with 64 mm between the eyes and 1250 px a unit of tangent: 64e-3 x 1250 / 2 = 40 px, 20 each eye.
constexpr int kShift = 20;

struct Color {
    float r, g, b;
};
const Color kLeftPicture{0.2f, 0.0f, 0.0f}, kRightPicture{0.0f, 0.2f, 0.0f}, kBlack{0.0f, 0.0f, 0.0f};
const Color kHud{0.0f, 0.0f, 1.0f}, kEdgeRight{1.0f, 1.0f, 1.0f}, kEdgeLeft{0.0f, 0.5f, 1.0f};
const Color kClear0{0.5f, 0.5f, 0.0f}, kClear1{0.0f, 0.5f, 0.5f};      // the clear middle, the first view's and the second's
const Color kDistance0{0.4f, 0.4f, 0.4f}, kDistance1{0.8f, 0.8f, 0.8f};  // the depth of field by distance
const Color kTint0{1.0f, 0.0f, 1.0f}, kTint1{0.5f, 0.0f, 1.0f};          // the damage tint
const Color kAlone0{0.0f, 1.0f, 0.5f}, kAlone1{0.0f, 0.3f, 1.0f};        // an effect only the first view draws (and its later twin)
const Color kReader0{0.3f, 0.3f, 1.0f}, kReader1{0.6f, 0.6f, 1.0f};      // an effect reading its view's picture
const Color kHudReader{0.9f, 0.9f, 1.0f};                                // a HUD piece reading an eye's picture

struct Gpu {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11Texture2D* window = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11Texture2D* staging = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11Buffer* constants = nullptr;
    ID3D11BlendState* blended = nullptr;
    ID3D11Texture2D* eyePicture = nullptr;  // half an eye: what the game's blur and its readers sample
    ID3D11ShaderResourceView* eyeView = nullptr;
    ID3D11ShaderResourceView* ownView = nullptr;  // an eye square: what each eye's picture is drawn from, while set (o20)
    std::vector<uint8_t> pixels;  // the last frame read back, RGBA
};

constexpr char kShaders[] = R"(
cbuffer C : register(b0) { float4 rect; float4 color; };
void VS(uint id : SV_VertexID, out float4 pos : SV_Position) {
    uint i = id % 6;
    pos = float4(i == 1 || i == 4 || i == 5 ? rect.z : rect.x, i == 0 || i == 1 || i == 4 ? rect.w : rect.y, 0, 1);
}
float4 PS(float4 pos : SV_Position) : SV_Target { return float4(color.rgb + TAG * 1e-9, 1); }
)";

ID3D11PixelShader* MakePs(Gpu& g, int tag, uint64_t sum) {
    char define[16];
    std::snprintf(define, sizeof(define), "%d", tag);
    const D3D_SHADER_MACRO macros[] = {{"TAG", define}, {nullptr, nullptr}};
    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    ID3D11PixelShader* ps = nullptr;
    if (SUCCEEDED(D3DCompile(kShaders, sizeof(kShaders) - 1, "test", macros, nullptr, "PS", "ps_4_0", 0, 0, &code, &errors)))
        g.device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &ps);
    if (errors)
        std::printf("shader: %s\n", static_cast<const char*>(errors->GetBufferPointer())), errors->Release();
    if (code)
        code->Release();
    if (ps)
        test::g_sums[ps] = sum;
    return ps;
}

bool Setup(Gpu& g) {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g.device, nullptr, &g.ctx)))
        return false;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = kWidth;
    d.Height = kEye;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(g.device->CreateTexture2D(&d, nullptr, &g.window)) || FAILED(g.device->CreateRenderTargetView(g.window, nullptr, &g.rtv)))
        return false;
    D3D11_TEXTURE2D_DESC s = d;
    s.Usage = D3D11_USAGE_STAGING;
    s.BindFlags = 0;
    s.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (FAILED(g.device->CreateTexture2D(&s, nullptr, &g.staging)))
        return false;
    D3D11_TEXTURE2D_DESC e = d;
    e.Width = e.Height = kEye / 2;
    e.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(g.device->CreateTexture2D(&e, nullptr, &g.eyePicture)) || FAILED(g.device->CreateShaderResourceView(g.eyePicture, nullptr, &g.eyeView)))
        return false;
    ID3DBlob* code = nullptr;
    const D3D_SHADER_MACRO macros[] = {{"TAG", "0"}, {nullptr, nullptr}};
    if (FAILED(D3DCompile(kShaders, sizeof(kShaders) - 1, "test", macros, nullptr, "VS", "vs_4_0", 0, 0, &code, nullptr)) ||
        FAILED(g.device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &g.vs)))
        return false;
    code->Release();
    D3D11_BUFFER_DESC b{};
    b.ByteWidth = 32;
    b.Usage = D3D11_USAGE_DYNAMIC;
    b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(g.device->CreateBuffer(&b, nullptr, &g.constants)))
        return false;
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;  // blended as far as the overlay can tell, the colour simply replaced
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    return SUCCEEDED(g.device->CreateBlendState(&bd, &g.blended));
}

enum class Vp { Window, Eye };

// How much bigger the drops' pattern was told what's drawn is laid (lensround.h Bigger), at each draw that went to the card.
std::vector<float> g_bigger;
// Every scissor rectangle a draw went out with while its rasterizer state had the scissor test on (the HUD's placed draws), while asked.
bool g_probe = false;
std::vector<D3D11_RECT> g_scissorsSeen;

// One draw as the game would make it: its viewport at the window's left edge (the window's or an eye's), its rectangle in that viewport's own -1..1, blended or
// not, reading an eye's picture or not; through the overlay first, drawn by the test if the overlay doesn't take it. True when the overlay took it.
bool Quad(Gpu& g, ID3D11PixelShader* ps, Vp vp, float x0, float x1, float y0, float y1, const Color& c, bool blended, bool reads, UINT count) {
    ID3D11DeviceContext* ctx = g.ctx;
    const D3D11_VIEWPORT v{0.0f, 0.0f, vp == Vp::Window ? float(kWidth) : float(kEye), float(kEye), 0.0f, 1.0f};
    ctx->RSSetViewports(1, &v);
    ctx->RSSetState(nullptr);
    ctx->OMSetBlendState(blended ? g.blended : nullptr, nullptr, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(nullptr, 0);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(ctx->Map(g.constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        const float data[8] = {x0, y0, x1, y1, c.r, c.g, c.b, 1.0f};
        std::memcpy(m.pData, data, sizeof(data));
        ctx->Unmap(g.constants, 0);
    }
    ctx->VSSetShader(g.vs, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &g.constants);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &g.constants);
    ID3D11ShaderResourceView* view = reads ? g.eyeView : blended ? nullptr : g.ownView;
    ctx->PSSetShaderResources(0, 1, &view);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->OMSetRenderTargets(1, &g.rtv, nullptr);
    const auto draw = [&] {
        g_bigger.push_back(lensround::detail::t_bigger);
        if (g_probe) {
            ID3D11RasterizerState* rs = nullptr;
            ctx->RSGetState(&rs);
            D3D11_RASTERIZER_DESC d{};  // (no state: the default, no scissor test)
            if (rs)
                rs->GetDesc(&d), rs->Release();
            if (d.ScissorEnable) {
                D3D11_RECT r[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
                UINT n = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
                ctx->RSGetScissorRects(&n, r);
                g_scissorsSeen.insert(g_scissorsSeen.end(), r, r + n);
            }
        }
        ctx->Draw(count, 0);
    };
    const bool took = overlay::Draw(ctx, count, draw);
    if (!took)
        draw();
    return took;
}

// Eye pixels (x across an eye, y down) to the viewport's -1..1 for an eye's viewport.
float Nx(float px) { return px / kEye * 2.0f - 1.0f; }
float Ny(float py) { return 1.0f - py / kEye * 2.0f; }

struct Shaders {
    ID3D11PixelShader *picture, *hud, *edgeR, *edgeL, *clear, *distance, *tint, *alone, *reader, *hudReader;
};

// What a frame draws (each a switch): the pieces laid out apart from each other on the eye's square. The depth of field's two composites by each view
// unless one's left out (a frame where only one view draws one: never seen in the game, the review of 2e323f2).
struct Frame {
    bool clear = true, distance = true, tint = true, alone = false, aloneTwin = false, reader = false, hudReader = false, hud = true, edges = true;
    bool firstClear = true, secondClear = true, firstDistance = true, secondDistance = true;
};


void ReadBack(Gpu& g) {
    g.ctx->CopyResource(g.staging, g.window);
    D3D11_MAPPED_SUBRESOURCE m{};
    g.pixels.assign(kWidth * kEye * 4, 0);
    if (SUCCEEDED(g.ctx->Map(g.staging, 0, D3D11_MAP_READ, 0, &m))) {
        for (UINT y = 0; y < kEye; ++y)
            std::memcpy(&g.pixels[y * kWidth * 4], static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kWidth * 4);
        g.ctx->Unmap(g.staging, 0);
    }
}

void RunFrame(Gpu& g, const Shaders& s, const Frame& f, int* taken = nullptr) {
    int took = 0;
    const float black[4] = {0, 0, 0, 1};
    g.ctx->ClearRenderTargetView(g.rtv, black);
    // The left eye's picture onto the window (unblended, the window's viewport, its geometry over the left half), then its own effects.
    took += Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kLeftPicture, false, false, 6);
    if (f.clear && f.firstClear)  // the suppression blur's clear middle: the window's viewport, a band across the left half, reading the eye's blurred picture
        took += Quad(g, s.clear, Vp::Window, -1.0f, 0.0f, Ny(80), Ny(20), kClear0, true, true, 6);
    if (f.distance && f.firstDistance)  // the depth of field by distance, an eye's viewport (never seen in the game: the case dofroute is for)
        took += Quad(g, s.distance, Vp::Eye, Nx(600), Nx(700), Ny(750), Ny(650), kDistance0, true, true, 6);
    if (f.tint)  // the damage tint: no picture read, an eye's viewport
        took += Quad(g, s.tint, Vp::Eye, Nx(400), Nx(500), Ny(550), Ny(450), kTint0, true, false, 24);
    if (f.alone)
        took += Quad(g, s.alone, Vp::Eye, Nx(800), Nx(900), Ny(400), Ny(300), kAlone0, true, false, 24);
    if (f.reader)
        took += Quad(g, s.reader, Vp::Eye, Nx(100), Nx(200), Ny(350), Ny(250), kReader0, true, true, 24);
    // The right eye's picture, drawn by the game at the left edge too.
    took += Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kRightPicture, false, false, 6);
    // Its own effects, then the HUD.
    if (f.clear && f.secondClear)
        took += Quad(g, s.clear, Vp::Window, -1.0f, 0.0f, Ny(80), Ny(20), kClear1, true, true, 6);
    if (f.distance && f.secondDistance)
        took += Quad(g, s.distance, Vp::Eye, Nx(600), Nx(700), Ny(750), Ny(650), kDistance1, true, true, 6);
    if (f.tint)
        took += Quad(g, s.tint, Vp::Eye, Nx(400), Nx(500), Ny(550), Ny(450), kTint1, true, false, 24);
    if (f.aloneTwin)
        took += Quad(g, s.alone, Vp::Eye, Nx(800), Nx(900), Ny(400), Ny(300), kAlone1, true, false, 24);
    if (f.reader)
        took += Quad(g, s.reader, Vp::Eye, Nx(100), Nx(200), Ny(350), Ny(250), kReader1, true, true, 24);
    if (f.hud)
        took += Quad(g, s.hud, Vp::Eye, Nx(250), Nx(350), Ny(600), Ny(400), kHud, true, false, 6);
    if (f.edges) {
        took += Quad(g, s.edgeR, Vp::Eye, Nx(950), Nx(1000), Ny(200), Ny(100), kEdgeRight, true, false, 6);
        took += Quad(g, s.edgeL, Vp::Eye, Nx(0), Nx(50), Ny(900), Ny(800), kEdgeLeft, true, false, 6);
    }
    if (f.hudReader)
        took += Quad(g, s.hudReader, Vp::Eye, Nx(600), Nx(700), Ny(950), Ny(850), kHudReader, true, true, 6);
    // Present.
    overlay::FinishFrame(nullptr);
    overlay::NewFrame();
    ReadBack(g);
    if (taken)
        *taken = took;
}

bool Is(const Gpu& g, int x, int y, const Color& c) {
    const uint8_t* p = &g.pixels[(static_cast<size_t>(y) * kWidth + x) * 4];
    return std::abs(p[0] - int(c.r * 255.0f + 0.5f)) <= 2 && std::abs(p[1] - int(c.g * 255.0f + 0.5f)) <= 2 && std::abs(p[2] - int(c.b * 255.0f + 0.5f)) <= 2;
}

std::string At(const Gpu& g, int x, int y) {
    const uint8_t* p = &g.pixels[(static_cast<size_t>(y) * kWidth + x) * 4];
    char s[48];
    std::snprintf(s, sizeof(s), "(%d,%d): %d %d %d", x, y, p[0], p[1], p[2]);
    return s;
}

// A list of pixel expectations, all of which must hold; the first that doesn't is said.
struct Expect {
    int x, y;
    Color c;
    const char* what;
};
bool All(const Gpu& g, std::initializer_list<Expect> list, std::string& wrong) {
    for (const Expect& e : list)
        if (!Is(g, e.x, e.y, e.c)) {
            wrong = std::string(e.what) + " " + At(g, e.x, e.y);
            return false;
        }
    wrong = "all as expected";
    return true;
}

// A check of pixel expectations, said with the first that doesn't hold (All before Report: the order a call's arguments are worked out in is the
// compiler's, and a "wrong" read before All rewrote it was said as garbage).
void ReportAll(const Gpu& g, const char* id, const char* what, std::initializer_list<Expect> list) {
    std::string wrong;
    const bool pass = All(g, list, wrong);
    Report(id, what, pass, "%s", wrong.c_str());
}

// The switches as each check wants them (the mod's own defaults but the HUD at 2 m: "huddepth 0" is the default, checked in o1).
void Defaults() {
    overlay::SetDofRoute(true);
    overlay::SetCensus(true);
    overlay::SetReaders(false);
    overlay::SetHold(false);
    overlay::SetHudDepth(2.0f);
    overlay::SetHudScale(1.0f);
    overlay::SetHudEye(0);
    test::g_rightAtLeft = true;
    scopeview::g_drawing = false;
}

// ---- o11-o14: the game's hit indicator (hudmarks.h) ----
// A texture the HUD's pixel shader has in its first slot: width x height of a format, one mip, filled with data (or zeros), marked as the texture hook
// marks it (kNone: no private data at all).
struct Sheet {
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
};
Sheet MakeSheet(Gpu& g, UINT w, UINT h, DXGI_FORMAT format, hudmarks::Mark mark, const uint8_t* data = nullptr) {
    Sheet s;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = w;
    d.Height = h;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.Format = format;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_IMMUTABLE;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const bool block = format == DXGI_FORMAT_BC1_UNORM || format == DXGI_FORMAT_BC3_UNORM;
    const UINT pitch = block ? (w / 4) * (format == DXGI_FORMAT_BC1_UNORM ? 8 : 16) : w * 4;
    const UINT rows = block ? h / 4 : h;
    std::vector<uint8_t> zeros(static_cast<size_t>(pitch) * rows, 0);
    D3D11_SUBRESOURCE_DATA init{data ? data : zeros.data(), pitch, 0};
    if (FAILED(g.device->CreateTexture2D(&d, &init, &s.texture)) || FAILED(g.device->CreateShaderResourceView(s.texture, nullptr, &s.view)))
        return s;
    if (mark != hudmarks::kNone)
        s.texture->SetPrivateData(hudmarks::kMarkGuid, 1, &mark);
    return s;
}
void Drop(Sheet& s) {
    if (s.view)
        s.view->Release();
    if (s.texture)
        s.texture->Release();
    s = Sheet{};
}

// One HUD piece after both eyes' pictures, its pixel shader's first slot that sheet (a quad of count indices: 6, or 24 for four quads' worth): through
// the overlay first, drawn by the test if the overlay doesn't take it. True when taken.
bool HudOn(Gpu& g, ID3D11PixelShader* ps, ID3D11ShaderResourceView* sheet, float x0, float x1, float y0, float y1, const Color& c, UINT count) {
    ID3D11DeviceContext* ctx = g.ctx;
    const D3D11_VIEWPORT v{0.0f, 0.0f, float(kEye), float(kEye), 0.0f, 1.0f};
    ctx->RSSetViewports(1, &v);
    ctx->RSSetState(nullptr);
    ctx->OMSetBlendState(g.blended, nullptr, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(nullptr, 0);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(ctx->Map(g.constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        const float data[8] = {x0, y0, x1, y1, c.r, c.g, c.b, 1.0f};
        std::memcpy(m.pData, data, sizeof(data));
        ctx->Unmap(g.constants, 0);
    }
    ctx->VSSetShader(g.vs, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &g.constants);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &g.constants);
    ctx->PSSetShaderResources(0, 1, &sheet);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->OMSetRenderTargets(1, &g.rtv, nullptr);
    const auto draw = [&] { ctx->Draw(count, 0); };
    const bool took = overlay::Draw(ctx, count, draw);
    if (!took)
        draw();
    ID3D11ShaderResourceView* none = nullptr;
    ctx->PSSetShaderResources(0, 1, &none);
    return took;
}

// A HUD piece of the frame: on a sheet, with its indices, at a spot of its own in the eye (x px across), its colour.
struct Piece {
    ID3D11ShaderResourceView* sheet;
    UINT count;
    int x;
    Color c;
};
// A frame of the two eyes' pictures and those pieces (each 40 px square, rows 480-520), the frame finished and read back.
void RunPieces(Gpu& g, const Shaders& s, std::initializer_list<Piece> pieces) {
    const float black[4] = {0, 0, 0, 1};
    g.ctx->ClearRenderTargetView(g.rtv, black);
    Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kLeftPicture, false, false, 6);
    Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kRightPicture, false, false, 6);
    for (const Piece& p : pieces)
        HudOn(g, s.hud, p.sheet, Nx(float(p.x)), Nx(float(p.x + 40)), Ny(520), Ny(480), p.c, p.count);
    overlay::FinishFrame(nullptr);
    overlay::NewFrame();
    ReadBack(g);
}

// The hit indicator's sheet as the game's own file has it (tools\gamesounds --ui hitindicator --out build\gameui: its first mip, 256 bytes), when it's
// there; empty otherwise.
std::vector<uint8_t> GameHitSheet() {
    std::vector<uint8_t> bytes;
    FILE* f = nullptr;
    if (fopen_s(&f, "build\\gameui\\ui\\ui_assets_hitindicator_hitindicator_i1.mip0.bin", "rb") != 0 || !f)
        return bytes;
    bytes.resize(1024);
    bytes.resize(std::fread(bytes.data(), 1, bytes.size(), f));
    std::fclose(f);
    return bytes;
}

void HitMarkRows(Gpu& g, const Shaders& s) {
    Defaults();
    overlay::SetHudDepth(0.0f);  // (the HUD at infinity, as the mod's default: the same pixels in both eyes)
    overlay::SetKeepCrosshair(false);
    overlay::SetKeepHitMarkers(false);
    const Color kHit{1.0f, 1.0f, 0.0f}, kOtherArt{0.0f, 1.0f, 1.0f}, kText{0.5f, 0.5f, 1.0f};  // (none orange: the orange markers' key would take it)
    Sheet hit = MakeSheet(g, 16, 16, DXGI_FORMAT_BC3_UNORM, hudmarks::kHitIndicator);
    Sheet art = MakeSheet(g, 16, 16, DXGI_FORMAT_BC3_UNORM, hudmarks::kOther);
    Sheet bare = MakeSheet(g, 16, 16, DXGI_FORMAT_BC3_UNORM, hudmarks::kNone);
    Sheet bc1 = MakeSheet(g, 16, 16, DXGI_FORMAT_BC1_UNORM, hudmarks::kNone);
    Sheet tall = MakeSheet(g, 16, 32, DXGI_FORMAT_BC3_UNORM, hudmarks::kNone);
    Sheet cross = MakeSheet(g, 128, 64, DXGI_FORMAT_BC3_UNORM, hudmarks::kNone);
    Sheet font = MakeSheet(g, 64, 32, DXGI_FORMAT_BC3_UNORM, hudmarks::kNone);
    if (!hit.view || !art.view || !bare.view || !bc1.view || !tall.view || !cross.view || !font.view) {
        Skip("o11", "WARP made no BC1 or BC3 sheet here");
    } else {
        // o11: the default: the hit indicator's quads gone from both eyes, by its mark (any count) and a bare 16x16 BC3 quad by its size; everything else
        // drawn in both eyes as before; the crosshair's sheet as before (left out).
        const size_t logWas = test::g_log.size();
        RunPieces(g, s,
                  {{hit.view, 6, 100, kHit}, {hit.view, 24, 160, kHit}, {bare.view, 6, 220, kHit}, {bare.view, 12, 280, kOtherArt}, {art.view, 6, 340, kOtherArt},
                   {bc1.view, 6, 400, kOtherArt}, {tall.view, 6, 460, kOtherArt}, {cross.view, 6, 520, kHit}, {font.view, 6, 580, kText}});
        ReportAll(g, "o11",
                  "the game's hit indicator left out of both eyes by default: its own sheet by its mark (6 and 24 indices), a 16x16 BC3 quad with no mark by "
                  "its size; a 12-index draw on a bare one, another's marked sheet, a 16x16 BC1, a 16x32 BC3 and the HUD's other sheets drawn in both "
                  "eyes; the crosshair's 128x64 BC3 quad left out as before",
                  {{120, 500, kLeftPicture, "left: the hit indicator's quad (marked, 6)"}, {1120, 500, kRightPicture, "right: the same"},
                   {180, 500, kLeftPicture, "left: marked, 24"}, {1180, 500, kRightPicture, "right: marked, 24"},
                   {240, 500, kLeftPicture, "left: a bare 16x16 BC3 quad"}, {1240, 500, kRightPicture, "right: a bare 16x16 BC3 quad"},
                   {300, 500, kOtherArt, "left: a bare 16x16 BC3 sheet's 12 indices"}, {1300, 500, kOtherArt, "right: the same"},
                   {360, 500, kOtherArt, "left: another's marked sheet"}, {1360, 500, kOtherArt, "right: another's marked sheet"},
                   {420, 500, kOtherArt, "left: a 16x16 BC1"}, {1420, 500, kOtherArt, "right: a 16x16 BC1"}, {480, 500, kOtherArt, "left: a 16x32 BC3"},
                   {1480, 500, kOtherArt, "right: a 16x32 BC3"}, {540, 500, kLeftPicture, "left: the crosshair's quad"},
                   {1540, 500, kRightPicture, "right: the crosshair's quad"}, {600, 500, kText, "left: the HUD's 64x32 sheet"},
                   {1600, 500, kText, "right: the HUD's 64x32 sheet"}});
        // o12: its lines: said once as the first goes, by how it was known; the second's count; "tail" draw by draw.
        overlay::LogNextFrame();
        RunPieces(g, s, {{hit.view, 6, 100, kHit}});  // (the frame "tail" was asked in: the next one logs)
        RunPieces(g, s, {{hit.view, 6, 100, kHit}, {bare.view, 6, 220, kHit}});
        int said = 0, tail = 0;
        bool byData = false;
        for (size_t i = logWas; i < test::g_log.size(); ++i) {
            const std::string& l = test::g_log[i];
            if (l.find("the game's hit indicator (the X round the middle of the view at a hit) left out of the HUD") != std::string::npos) {
                ++said;
                byData = l.find("known by its data") != std::string::npos;
            }
            if (l.find("left out: the game's hit indicator") != std::string::npos)
                ++tail;
        }
        Sleep(1050);  // (the second's line: at the next frame a second on)
        const size_t secondFrom = test::g_log.size();
        RunPieces(g, s, {{hit.view, 6, 100, kHit}});
        std::string secondLine;
        for (size_t i = secondFrom; i < test::g_log.size() && secondLine.empty(); ++i)
            if (test::g_log[i].find("draws of the game's hit indicator left out") != std::string::npos)
                secondLine = test::g_log[i];
        const bool second = !secondLine.empty();
        Report("o12", "its lines: said once as the first is left out (by its data), \"tail\" a line a draw, the second's count", said == 1 && byData && tail >= 1 && second,
               "said %d time(s)%s; %d \"tail\" line(s); the second's line %s", said, byData ? " (by its data)" : "", tail,
               second ? secondLine.c_str() : "missing");
        // o13: "hitmarkers 1": every one of them drawn in both eyes as the game lays it out; off again, gone again. "crosshair 1" alone keeps the crosshair, not them.
        overlay::SetKeepHitMarkers(true);
        RunPieces(g, s, {{hit.view, 6, 100, kHit}, {bare.view, 6, 220, kHit}, {cross.view, 6, 520, kHit}});
        std::string kept;
        const bool keptAll = All(g, {{120, 500, kHit, "left: marked"}, {1120, 500, kHit, "right: marked"}, {240, 500, kHit, "left: bare"},
                                     {1240, 500, kHit, "right: bare"}, {540, 500, kLeftPicture, "left: the crosshair still out"}}, kept);
        overlay::SetKeepHitMarkers(false);
        overlay::SetKeepCrosshair(true);
        RunPieces(g, s, {{hit.view, 6, 100, kHit}, {cross.view, 6, 520, kHit}});
        std::string crossOnly;
        const bool crossKept = All(g, {{120, 500, kLeftPicture, "left: marked out again"}, {1120, 500, kRightPicture, "right: marked out again"},
                                       {540, 500, kHit, "left: the crosshair kept"}, {1540, 500, kHit, "right: the crosshair kept"}}, crossOnly);
        overlay::SetKeepCrosshair(false);
        Report("o13", "weapon.txt hitmarkers 1 keeps them in both eyes (the crosshair still out); off again they go; crosshair 1 keeps the crosshair alone",
               keptAll && crossKept, "hitmarkers 1: %s; crosshair 1: %s", kept.c_str(), crossOnly.c_str());
    }
    // o13b: the red arcs where a hit came from, on a sheet of the crosshair's size told by its mark: out by default, whatever the crosshair's word; kept by
    // their own ("huddamage 1", "gamehud 1"), the crosshair out all the same.
    if (Sheet arcs = MakeSheet(g, 128, 64, DXGI_FORMAT_BC3_UNORM, hudmarks::kDamageArcs), ticks = MakeSheet(g, 128, 64, DXGI_FORMAT_BC3_UNORM, hudmarks::kNone); arcs.view && ticks.view) {
        const auto run = [&](bool keepArcs, bool keepCross, const Color& arcAt, const Color& arcRight, const Color& crossAt, std::string& said) {
            overlay::SetKeepDamageArcs(keepArcs);
            overlay::SetKeepCrosshair(keepCross);
            RunPieces(g, s, {{arcs.view, 6, 100, kHit}, {ticks.view, 6, 520, kHit}});
            return All(g, {{120, 500, arcAt, "left: the arcs"}, {1120, 500, arcRight, "right: the arcs"}, {540, 500, crossAt, "left: the crosshair"}}, said);
        };
        std::string a, b, c;
        const bool out = run(false, false, kLeftPicture, kRightPicture, kLeftPicture, a), cross = run(false, true, kLeftPicture, kRightPicture, kHit, b),
                   kept = run(true, false, kHit, kHit, kLeftPicture, c);
        overlay::SetKeepDamageArcs(false);
        overlay::SetKeepCrosshair(false);
        Report("o13b", "the red arcs where a hit came from left out of both eyes, with the crosshair kept too; \"huddamage 1\" keeps them, the crosshair out", out && cross && kept,
               "%s; crosshair 1: %s; huddamage 1: %s", a.c_str(), b.c_str(), c.c_str());
        Drop(arcs), Drop(ticks);
    }
    // o14a: their sheet by its data, the crosshair's told apart (the game's own: tools\gamesounds --ui ui/assets/damageindicator --out build\gameui, and --ui ui/assets/crosshair).
    {
        std::vector<uint8_t> bytes(8192);
        for (size_t i = 0; i < bytes.size(); ++i)
            bytes[i] = static_cast<uint8_t>(i * 13 + 5);
        const bool rules = hudmarks::ArcsMarkOf(128, 64, 77, 1, 1, bytes.data(), 512) == hudmarks::kNone && hudmarks::ArcsMarkOf(128, 64, 77, 1, 1, nullptr, 512) == hudmarks::kNone &&
                           hudmarks::MarkOf(128, 64, 77, 1, 1, bytes.data(), 512) == hudmarks::kNone;
        const auto sheet = [](const char* path) {
            std::vector<uint8_t> b;
            FILE* f = nullptr;
            if (fopen_s(&f, path, "rb") != 0 || !f)
                return b;
            b.resize(10000);
            b.resize(std::fread(b.data(), 1, b.size(), f));
            std::fclose(f);
            return b;
        };
        const std::vector<uint8_t> arcs = sheet("build\\gameui\\ui\\ui_assets_damageindicator_damageindicator_i1.mip0.bin"), cross = sheet("build\\gameui\\ui\\ui_assets_crosshair_crosshair_i1.mip0.bin");
        if (arcs.size() != 8192 || cross.size() != 8192) {
            Skip("o14a", "the game's own damage indicator and crosshair sheets aren't in build\\gameui\\ui (tools\\gamesounds --ui)");
        } else {
            std::vector<uint8_t> padded(16 * 640, 0);
            for (int row = 0; row < 16; ++row)
                std::memcpy(padded.data() + row * 640, arcs.data() + row * 512, 512);
            Report("o14a", "the game's own damage indicator sheet told by its data, a padded pitch too; its crosshair's, of the same size, not", rules &&
                   hudmarks::ArcsMarkOf(128, 64, 77, 1, 1, arcs.data(), 512) == hudmarks::kDamageArcs && hudmarks::ArcsMarkOf(128, 64, 77, 1, 1, padded.data(), 640) == hudmarks::kDamageArcs &&
                   hudmarks::ArcsMarkOf(128, 64, 77, 1, 1, cross.data(), 512) == hudmarks::kNone, "%016llx, the crosshair's %016llx",
                   static_cast<unsigned long long>(hudmarks::HashSheet(arcs.data(), 512, 16, 512)), static_cast<unsigned long long>(hudmarks::HashSheet(cross.data(), 512, 16, 512)));
        }
    }
    // o14: the texture hook's marks (hudmarks::MarkOf, as shaders.cpp runs it as the game makes a texture): the game's own sheet (build\gameui, made by
    // tools\gamesounds --ui hitindicator --out build\gameui) the hit indicator's, by its hash as the code has it; other data another's; its rows read by
    // their pitch (a padded pitch the same); no data, another size, kind, mip count or slice count, nothing.
    {
        uint8_t other[256];
        for (int i = 0; i < 256; ++i)
            other[i] = static_cast<uint8_t>(i * 7 + 3);
        uint8_t padded[4 * 80] = {};
        for (int row = 0; row < 4; ++row)
            std::memcpy(padded + row * 80, other + row * 64, 64);
        const bool rules = hudmarks::MarkOf(16, 16, 77, 1, 1, other, 64) == hudmarks::kOther && hudmarks::HashSheet(padded, 80) == hudmarks::HashSheet(other, 64) &&
                           hudmarks::MarkOf(16, 16, 77, 1, 1, nullptr, 64) == hudmarks::kNone && hudmarks::MarkOf(16, 16, 77, 1, 1, other, 32) == hudmarks::kNone &&
                           hudmarks::MarkOf(32, 16, 77, 1, 1, other, 64) == hudmarks::kNone && hudmarks::MarkOf(16, 16, 71, 1, 1, other, 64) == hudmarks::kNone &&
                           hudmarks::MarkOf(16, 16, 77, 5, 1, other, 64) == hudmarks::kNone && hudmarks::MarkOf(16, 16, 77, 1, 2, other, 64) == hudmarks::kNone &&
                           hudmarks::MarkOf(16, 16, 78, 1, 1, other, 64) == hudmarks::kOther && hudmarks::MarkOf(16, 16, 76, 1, 1, other, 64) == hudmarks::kOther &&
                           !hudmarks::LeaveOut(true, 6, 16, 16, 77, 1, hudmarks::kHitIndicator) && hudmarks::LeaveOut(false, 30, 16, 16, 77, 1, hudmarks::kHitIndicator) &&
                           !hudmarks::LeaveOut(false, 6, 16, 16, 77, 1, hudmarks::kOther) && hudmarks::LeaveOut(false, 6, 16, 16, 77, 1, hudmarks::kNone) &&
                           !hudmarks::LeaveOut(false, 12, 16, 16, 77, 1, hudmarks::kNone);
        const std::vector<uint8_t> game = GameHitSheet();
        if (game.size() != 256) {
            Report("o14", "the texture hook's marks: other data another's, a padded pitch the same, no data or another kind nothing (the game's own sheet: not "
                          "in build\\gameui, its half skipped)",
                   rules, "the rules %s", rules ? "as written" : "NOT as written");
            Skip("o14g", "the game's own hit indicator sheet (build\\gameui\\ui\\ui_assets_hitindicator_hitindicator_i1.mip0.bin: tools\\gamesounds --ui hitindicator "
                         "--out build\\gameui)");
        } else {
            uint8_t gamePadded[4 * 96] = {};
            for (int row = 0; row < 4; ++row)
                std::memcpy(gamePadded + row * 96, game.data() + row * 64, 64);
            const uint64_t hash = hudmarks::HashSheet(game.data(), 64);
            const bool gameRight = hash == hudmarks::kHitIndicatorHash && hudmarks::MarkOf(16, 16, 77, 1, 1, game.data(), 64) == hudmarks::kHitIndicator &&
                                   hudmarks::MarkOf(16, 16, 77, 1, 1, gamePadded, 96) == hudmarks::kHitIndicator;
            Report("o14", "the texture hook's marks: the game's own sheet the hit indicator's (by its hash, a padded pitch too); other data another's; no data "
                          "or another kind nothing",
                   rules && gameRight, "the game's sheet hashes %016llx (the code's %016llx); the rules %s", static_cast<unsigned long long>(hash),
                   static_cast<unsigned long long>(hudmarks::kHitIndicatorHash), rules ? "as written" : "NOT as written");
        }
    }
    for (Sheet* sh : {&hit, &art, &bare, &bc1, &tall, &cross, &font})
        Drop(*sh);
    Defaults();
}

// ---- o0h, o15-o32: "hudeye", the HUD laid into each eye's own square ----
// The HUD's layout as its movies have it: over the whole window, here 2000 x 1000. The game draws its pieces by indices, blended by their alpha, with the
// window's depth view bound, and sets no viewport for them: they come with the one set last. Here too: the pictures and the damage effect set theirs, the
// pieces none, so a viewport the overlay left behind would show in the next one.
bool g_frames = false;  // --frames: the hash of each picture with the word off

const Color kMarker{0.0f, 0.5f, 1.0f}, kPrompt{1.0f, 1.0f, 1.0f}, kMap{0.0f, 1.0f, 1.0f}, kAmmo{0.5f, 0.5f, 1.0f};
const Color kFilm{0.1f, 0.1f, 0.4f}, kOrange{1.0f, 0.5f, 0.0f};

using Picture = std::vector<uint8_t>;

constexpr char kHudShader[] = R"(
cbuffer C : register(b0) { float4 rect; float4 color; };
float4 PS(float4 pos : SV_Position) : SV_Target { return color; }
)";

struct HudGpu {
    ID3D11PixelShader *piece = nullptr, *mask = nullptr, *effect = nullptr, *letters = nullptr, *reader = nullptr;
    ID3D11BlendState *alpha = nullptr, *add = nullptr;      // the HUD's two blends
    ID3D11BlendState *tint = nullptr, *noColour = nullptr;  // the damage effect's (added on, colours alone); a mask drawn unblended that writes no colour
    ID3D11DepthStencilState *flat = nullptr, *write = nullptr, *test = nullptr;  // no depth, no stencil; a mask into the stencil; what it cuts
    ID3D11RasterizerState* cut = nullptr;                                    // the scissor test on
    ID3D11Texture2D *depth = nullptr, *aside = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11RenderTargetView* asideView = nullptr;  // a picture of the HUD's own, an eye square
    Sheet half;  // half an eye square: what each eye's picture is drawn from behind the pause menu
    Sheet own, other, font;  // an eye square, as each eye's picture is drawn from; a film's or a loading screen's; one channel of 8 bits, half an eye square
    bool ok = false;
};

HudGpu MakeHudGpu(Gpu& g) {
    HudGpu h;
    ID3DBlob* code = nullptr;
    if (FAILED(D3DCompile(kHudShader, sizeof(kHudShader) - 1, "hud", nullptr, nullptr, "PS", "ps_4_0", 0, 0, &code, nullptr)))
        return h;
    const auto shader = [&](uint64_t sum) {
        ID3D11PixelShader* ps = nullptr;
        if (SUCCEEDED(g.device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &ps)))
            test::g_sums[ps] = sum;
        return ps;
    };
    // (The game's own checksums: its icons', its masks', the damage effect's, its letters', a panel's.)
    h.piece = shader(0xd3ecc4db494e15b8ull);
    h.mask = shader(0x5bada304376d5246ull);
    h.effect = shader(0xc5e1435d61066610ull);
    h.letters = shader(0x3e75fa4c5758a802ull);
    h.reader = shader(0x2372326c044f75dbull);
    code->Release();
    D3D11_BLEND_DESC b{};
    b.RenderTarget[0] = {TRUE, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD,
                         D3D11_COLOR_WRITE_ENABLE_ALL};
    g.device->CreateBlendState(&b, &h.alpha);
    b.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    g.device->CreateBlendState(&b, &h.add);
    b.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    g.device->CreateBlendState(&b, &h.tint);
    b.RenderTarget[0] = {FALSE, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 0};
    g.device->CreateBlendState(&b, &h.noColour);
    D3D11_DEPTH_STENCIL_DESC d{};
    d.DepthFunc = D3D11_COMPARISON_ALWAYS;
    d.StencilReadMask = d.StencilWriteMask = 0xFF;
    d.FrontFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS};
    d.BackFace = d.FrontFace;
    g.device->CreateDepthStencilState(&d, &h.flat);
    d.StencilEnable = TRUE;
    g.device->CreateDepthStencilState(&d, &h.write);
    d.FrontFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_COMPARISON_EQUAL};
    d.BackFace = d.FrontFace;
    g.device->CreateDepthStencilState(&d, &h.test);
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID;
    r.CullMode = D3D11_CULL_NONE;
    r.DepthClipEnable = TRUE;
    r.ScissorEnable = TRUE;
    g.device->CreateRasterizerState(&r, &h.cut);
    D3D11_TEXTURE2D_DESC t{};
    t.Width = kWidth;
    t.Height = kEye;
    t.MipLevels = t.ArraySize = 1;
    t.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    t.SampleDesc.Count = 1;
    t.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    if (SUCCEEDED(g.device->CreateTexture2D(&t, nullptr, &h.depth)))
        g.device->CreateDepthStencilView(h.depth, nullptr, &h.dsv);
    t.Width = kEye;
    t.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    t.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (SUCCEEDED(g.device->CreateTexture2D(&t, nullptr, &h.aside)))
        g.device->CreateRenderTargetView(h.aside, nullptr, &h.asideView);
    h.own = MakeSheet(g, kEye, kEye, DXGI_FORMAT_R8G8B8A8_UNORM, hudmarks::kNone);
    h.half = MakeSheet(g, kEye / 2, kEye / 2, DXGI_FORMAT_R8G8B8A8_UNORM, hudmarks::kNone);
    h.other = MakeSheet(g, 1280, 720, DXGI_FORMAT_R8G8B8A8_UNORM, hudmarks::kNone);
    h.font = MakeSheet(g, kEye / 2, kEye / 2, DXGI_FORMAT_R8_UNORM, hudmarks::kNone);
    h.ok = h.piece && h.mask && h.effect && h.letters && h.reader && h.alpha && h.add && h.tint && h.noColour && h.flat && h.write && h.test && h.cut &&
           h.dsv && h.asideView && h.own.view && h.half.view && h.other.view && h.font.view;
    return h;
}

// A piece of the HUD, at its place in the layout (px of the window's 2000 x 1000).
struct HudPiece {
    float x0, x1, y0, y1;
    Color c;
    float alpha = 1.0f;
    UINT count = 6;  // its indices (more than 6: the same quad again)
    // Plain; added on; a mask into the stencil (blended, nothing of it seen, as the game's), one drawn unblended with no colour, one with no render target;
    // what a mask cuts; one drawn unblended; one into a picture of the HUD's own.
    enum Kind { kPlain, kAdd, kMask, kMaskBare, kMaskAlone, kMasked, kBare, kAside } kind = kPlain;
    UINT ref = 0;                     // the mask's number in the stencil
    ID3D11PixelShader* ps = nullptr;  // (none: the HUD's own)
    ID3D11ShaderResourceView* sheet = nullptr;
    const D3D11_RECT* cut = nullptr;       // the scissor test on, with this rectangle of the window's
    const D3D11_VIEWPORT* own = nullptr;  // a viewport the game sets for it
    bool indices = true;
    const float* block = nullptr;  // drawn the game's way, with constants of its own (overlayplace.h): these instead of the rectangle and the colour above
};
void (*g_setBlock)(Gpu& g, ID3D11PixelShader* ps, ID3D11ShaderResourceView* sheet, const float* block) = nullptr;
// The same piece, of another kind.
HudPiece With(HudPiece p, HudPiece::Kind kind, UINT ref = 0) {
    p.kind = kind;
    p.ref = ref;
    return p;
}

// An eye's own for each eye; the same at half the size; two of another size (a loading screen's); a film's one; none (the loading screens of 2026-12-16).
enum class Pictures { kLevel, kPaused, kLoading, kFilm, kNone };
struct HudFrame {
    int effectAt = -1;  // the damage effect's pass before that piece: 24 vertices with an eye's viewport (black added on: no pixel changes); -1 none
    Pictures pictures = Pictures::kLevel;
    bool bare = false;  // drawn with no overlay at all, as the game itself draws
};

// What a draw must find as it was once the overlay has been: compared before and after every piece (o29).
struct State {
    UINT viewports = 4, rects = 4;
    D3D11_VIEWPORT viewport[4] = {};
    D3D11_RECT rect[4] = {};
    void *raster = nullptr, *target = nullptr, *depth = nullptr;
    explicit State(ID3D11DeviceContext* ctx) {
        ctx->RSGetViewports(&viewports, viewport);
        ctx->RSGetScissorRects(&rects, rect);
        ID3D11RasterizerState* rs = nullptr;
        ID3D11RenderTargetView* rtv = nullptr;
        ID3D11DepthStencilView* dsv = nullptr;
        ctx->RSGetState(&rs);
        ctx->OMGetRenderTargets(1, &rtv, &dsv);
        raster = rs, target = rtv, depth = dsv;
        for (IUnknown* u : {static_cast<IUnknown*>(rs), static_cast<IUnknown*>(rtv), static_cast<IUnknown*>(dsv)})
            if (u)
                u->Release();  // (only compared)
    }
    bool operator==(const State& o) const {
        return viewports == o.viewports && rects == o.rects && raster == o.raster && target == o.target && depth == o.depth &&
               std::memcmp(viewport, o.viewport, viewports * sizeof(viewport[0])) == 0 && std::memcmp(rect, o.rect, rects * sizeof(rect[0])) == 0;
    }
};
int g_piecesDrawn = 0, g_stateLost = 0;
int g_cardDraws = 0;  // how many times the last frame's pieces went to the card

// A quad from (x0, y0), its top left, to (x1, y1) in the viewport's own -1..1 (y up).
void SetQuad(Gpu& g, ID3D11PixelShader* ps, ID3D11ShaderResourceView* sheet, float x0, float x1, float y0, float y1, const Color& c, float alpha) {
    ID3D11DeviceContext* ctx = g.ctx;
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(ctx->Map(g.constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        const float data[8] = {x0, y1, x1, y0, c.r, c.g, c.b, alpha};
        std::memcpy(m.pData, data, sizeof(data));
        ctx->Unmap(g.constants, 0);
    }
    ctx->VSSetShader(g.vs, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &g.constants);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &g.constants);
    ctx->PSSetShaderResources(0, 1, &sheet);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

// A frame of the pictures and these pieces, finished and read back; how many of the pieces the overlay took.
int RunHud(Gpu& g, const HudGpu& h, const Shaders& s, const HudFrame& f, const std::vector<HudPiece>& pieces) {
    ID3D11DeviceContext* ctx = g.ctx;
    const auto emit = [&](UINT count, bool indexed) {
        const auto draw = [&] {
            ctx->Draw(count, 0);
            ++g_cardDraws;
        };
        const bool took = !f.bare && overlay::Draw(ctx, count, draw, indexed);
        if (!took)
            draw();
        return took;
    };
    const D3D11_VIEWPORT window{0.0f, 0.0f, float(kWidth), float(kEye), 0.0f, 1.0f}, eye{0.0f, 0.0f, float(kEye), float(kEye), 0.0f, 1.0f};
    const float black[4] = {0, 0, 0, 1};
    ctx->ClearRenderTargetView(g.rtv, black);
    ctx->ClearDepthStencilView(h.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    ctx->RSSetScissorRects(0, nullptr);
    const auto picture = [&](const Color& c, float x0, float x1) {
        ctx->RSSetViewports(1, &window);
        ctx->RSSetState(nullptr);
        ctx->OMSetRenderTargets(1, &g.rtv, nullptr);
        ctx->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
        ctx->OMSetDepthStencilState(h.flat, 0);
        SetQuad(g, s.picture, f.pictures == Pictures::kLevel ? h.own.view : f.pictures == Pictures::kPaused ? h.half.view : h.other.view, x0, x1, 1.0f, -1.0f, c, 1.0f);
        emit(6, false);
    };
    const auto effect = [&] {
        ctx->RSSetViewports(1, &eye);
        ctx->RSSetState(nullptr);
        ctx->OMSetBlendState(h.tint, nullptr, 0xFFFFFFFF);
        ctx->OMSetDepthStencilState(h.flat, 0);
        SetQuad(g, h.effect, nullptr, -1.0f, 1.0f, 1.0f, -1.0f, kBlack, 1.0f);
        emit(24, false);
    };
    if (f.pictures == Pictures::kFilm) {
        picture(kFilm, -8.0f / 9.0f, 8.0f / 9.0f);  // (16:9 in the window's 2:1, black at its sides)
    } else if (f.pictures == Pictures::kNone) {
        ctx->RSSetViewports(1, &window);
    } else {
        picture(kLeftPicture, -1.0f, 0.0f);
        if (f.effectAt >= 0)
            effect();  // (the first view's: left out, its like from the second view drawn into both eyes)
        picture(kRightPicture, -1.0f, 0.0f);
    }
    int taken = 0, at = 0;
    g_cardDraws = 0;
    for (const HudPiece& p : pieces) {
        if (at++ == f.effectAt)
            effect();
        if (p.own)
            ctx->RSSetViewports(1, p.own);
        ctx->OMSetRenderTargets(p.kind == HudPiece::kMaskAlone ? 0 : 1, p.kind == HudPiece::kAside ? &h.asideView : &g.rtv, p.kind == HudPiece::kAside ? nullptr : h.dsv);
        const bool mask = p.kind == HudPiece::kMask || p.kind == HudPiece::kMaskBare || p.kind == HudPiece::kMaskAlone;
        ctx->OMSetBlendState(p.kind == HudPiece::kAdd        ? h.add
                             : p.kind == HudPiece::kMaskBare ? h.noColour
                             : p.kind == HudPiece::kBare     ? nullptr
                                                             : h.alpha,
                             nullptr, 0xFFFFFFFF);
        ctx->OMSetDepthStencilState(mask ? h.write : p.kind == HudPiece::kMasked ? h.test : h.flat, p.ref);
        ctx->RSSetState(p.cut ? h.cut : nullptr);
        if (p.cut)
            ctx->RSSetScissorRects(1, p.cut);
        if (p.block)
            g_setBlock(g, p.ps, p.sheet, p.block);
        else
            SetQuad(g, p.ps ? p.ps : mask ? h.mask : h.piece, p.sheet, p.x0 / kEye - 1.0f, p.x1 / kEye - 1.0f, 1.0f - 2.0f * p.y0 / kEye, 1.0f - 2.0f * p.y1 / kEye, p.c,
                p.kind == HudPiece::kMask ? 0.0f : p.alpha);
        const State before(ctx);
        taken += emit(p.count, p.indices);
        ++g_piecesDrawn;
        g_stateLost += !(State(ctx) == before);
    }
    overlay::FinishFrame(nullptr);
    overlay::NewFrame();
    ReadBack(g);
    ID3D11ShaderResourceView* none = nullptr;
    ctx->PSSetShaderResources(0, 1, &none);
    return taken;
}

void SayFrame(const char* name, const Picture& p) {
    if (!g_frames)
        return;
    uint64_t hash = 1469598103934665603ull;  // FNV-1a
    for (uint8_t b : p)
        hash = (hash ^ b) * 1099511628211ull;
    std::printf("frame %s: %016llx\n", name, static_cast<unsigned long long>(hash));
}

// The frame's picture with the word off and on.
struct Both {
    Picture off, on;
    int tookOff = 0, tookOn = 0;
};
Both RunBoth(Gpu& g, const HudGpu& h, const Shaders& s, const char* name, const HudFrame& f, const std::vector<HudPiece>& pieces) {
    Both b;
    overlay::SetHudEye(0);
    b.tookOff = RunHud(g, h, s, f, pieces);
    b.off = g.pixels;
    SayFrame(name, b.off);
    overlay::SetHudEye(1);
    b.tookOn = RunHud(g, h, s, f, pieces);
    b.on = g.pixels;
    overlay::SetHudEye(0);
    return b;
}

// How many pixels two pictures differ in, and where first.
std::string Differ(const Picture& a, const Picture& b, int& count) {
    count = 0;
    char first[48] = "";
    for (size_t i = 0; i + 3 < a.size() && i + 3 < b.size(); i += 4)
        if (std::memcmp(&a[i], &b[i], 4) != 0 && count++ == 0)
            std::snprintf(first, sizeof(first), " (the first at %zu,%zu)", i / 4 % kWidth, i / 4 / kWidth);
    return std::to_string(count) + " pixels differ" + first;
}

// Where a colour is between two columns of the window: the box round all of it and how many pixels have it.
struct Box {
    int left = 0, top = 0, right = 0, bottom = 0, count = 0;  // right and bottom: past its last pixel
};
Box Find(const Picture& p, const Color& c, int from, int to) {
    const int want[3] = {int(c.r * 255.0f + 0.5f), int(c.g * 255.0f + 0.5f), int(c.b * 255.0f + 0.5f)};
    Box b;
    for (int y = 0; y < int(kEye); ++y)
        for (int x = from; x < to; ++x) {
            const uint8_t* q = &p[(size_t(y) * kWidth + x) * 4];
            if (std::abs(q[0] - want[0]) > 2 || std::abs(q[1] - want[1]) > 2 || std::abs(q[2] - want[2]) > 2)
                continue;
            if (!b.count++)
                b = {x, y, x + 1, y + 1, 1};
            b.left = std::min(b.left, x), b.right = std::max(b.right, x + 1), b.bottom = y + 1;
        }
    return b;
}
// All of it there and nothing missing inside.
bool Filled(const Box& b, int left, int right, int top, int bottom) {
    return b.left == left && b.right == right && b.top == top && b.bottom == bottom && b.count == (right - left) * (bottom - top);
}
std::string Say(const Box& b) {
    if (!b.count)
        return "none";
    char t[96];
    std::snprintf(t, sizeof(t), "%d-%d x %d-%d%s", b.left, b.right, b.top, b.bottom, b.count == (b.right - b.left) * (b.bottom - b.top) ? "" : " (not whole)");
    return t;
}
// A colour in both eyes at the same place of each eye's square, and nowhere else; said as it is.
bool InBoth(const Picture& p, const Color& c, int left, int right, int top, int bottom, std::string& said) {
    const Box l = Find(p, c, 0, kEye), r = Find(p, c, kEye, kWidth);
    said = "left eye " + Say(l) + ", right " + Say(r);
    return Filled(l, left, right, top, bottom) && Filled(r, int(kEye) + left, int(kEye) + right, top, bottom);
}
// A piece's, where the word is to put it: half its column of the window, its rows.
bool InBoth(const Picture& p, const HudPiece& q, std::string& said) {
    return InBoth(p, q.c, int(q.x0) / 2, int(q.x1) / 2, int(q.y0), int(q.y1), said);
}

// A whole HUD: a dark panel, a glow, a marker, a prompt straight ahead, the two corner panels, one of them cut by a mask.
std::vector<HudPiece> WholeHud() {
    return {{300, 900, 100, 300, kBlack, 0.5f},
            With({1250, 1450, 200, 400, {0.2f, 0.2f, 0.5f}, 0.4f}, HudPiece::kAdd),
            {1300, 1400, 250, 350, kMarker},
            {700, 1300, 600, 640, kPrompt, 0.8f},
            With({0, 84, 930, 1000, kBlack}, HudPiece::kMask, 1),
            With({-300, 400, 940, 990, kMap}, HudPiece::kMasked, 1),
            {1916, 2000, 930, 1000, kAmmo}};
}

int CountLog(size_t from, const char* text) {
    int n = 0;
    for (size_t i = from; i < test::g_log.size(); ++i)
        n += test::g_log[i].find(text) != std::string::npos;
    return n;
}

// Before any word is set: what a player without a weapon.txt has.
void HudEyeDefault(Gpu& g, const HudGpu& h, const Shaders& s) {
    if (!h.ok) {
        Skip("o0h", "WARP made no sheet, state or depth view for the HUD's rows here (o0h, o15-o32)");
        return;
    }
    const HudPiece marker{1300, 1400, 250, 350, kMarker};
    RunHud(g, h, s, HudFrame{}, {marker});
    std::string said;
    const bool both = InBoth(g.pixels, marker, said);
    Report("o0h", "hudeye as the mod starts, no word set: on (since 2026-12-22): a marker of the layout's right half whole in BOTH eyes, at half its window column", both, "%s", said.c_str());
}

#include "overlayplace.h"

// o45: a menu of the game's up and shown in the room (vrmenu.h): every piece of it into the menu's own picture, once, whatever "hudeye" says, the orange
// title and a mask with no target among them, and none of it into either eye; the eyes' pictures as ever. With nothing taken all goes as before.
void MenuRows(Gpu& g, const Shaders& s, HudGpu& h) {
    if (!h.ok)
        return;
    const std::vector<HudPiece> pieces = {With({600, 800, 200, 400, kBlack}, HudPiece::kMask, 1), With({400, 1000, 250, 350, kMarker}, HudPiece::kMasked, 1),
                                          With({200, 400, 700, 900, kBlack}, HudPiece::kMaskAlone, 2), {900, 1100, 600, 640, kPrompt}, {1100, 1500, 700, 760, kOrange}};
    for (const int word : {0, 1})
        for (const int at : {-1, 0}) {
            Defaults();
            overlay::SetHudEye(word);
            const HudFrame frame{at, Pictures::kPaused};
            const int before = RunHud(g, h, s, frame, pieces), beforeDraws = g_cardDraws;
            vrmenu::g_taking = true, vrmenu::g_taken = 0;
            const int took = RunHud(g, h, s, frame, pieces), draws = g_cardDraws;
            vrmenu::g_taking = false;
            const std::string left = At(g, 700, 300), right = At(g, 1700, 300);
// (Where each would be, in an eye by "hudeye" and across the window without it; a damage effect alone is drawn, once an eye.)
            bool clean = true;
            for (const int x : {350, 450, 500, 600, 650, 700, 900})
                for (const int y : {300, 620, 730})
                    clean = clean && Is(g, x, y, kLeftPicture) && Is(g, x + kEye, y, kRightPicture);
            const int after = RunHud(g, h, s, frame, pieces);
            Report("o45", "a menu shown in the room: its pieces taken once each into its own picture and none into an eye; not taken, all as before",
                   took == 5 && vrmenu::g_taken == 5 && draws == (at < 0 ? 0 : 2) && clean && before == after && g_cardDraws == beforeDraws,
                   "hudeye %d%s: %d pieces, %d taken, %d drawn by the overlay's own; the eyes %s %s; before %d (%d draws), after %d (%d)", word, at < 0 ? "" : ", hurt", took,
                   vrmenu::g_taken, draws, left.c_str(), right.c_str(), before, beforeDraws, after, g_cardDraws);
        }
    Defaults();
}

void HudEyeRows(Gpu& g, const Shaders& s, HudGpu& h) {
    Defaults();
    overlay::SetHudDepth(0.0f);
    if (!h.ok)
        return;  // (said at o0h)
    const HudFrame calm, hurt{0};
    {
        const HudPiece marker{1300, 1400, 250, 350, kMarker}, prompt{900, 1100, 600, 640, kPrompt}, map{0, 84, 930, 1000, kMap}, ammo{1916, 2000, 930, 1000, kAmmo};
        const Both b = RunBoth(g, h, s, "o15", calm, {marker, prompt, map, ammo});
        std::string said[4], off[4];
        bool on = true;
        int offRight = 0;
        const HudPiece* const all[4] = {&marker, &prompt, &map, &ammo};
        for (int i = 0; i < 4; ++i) {
            on = InBoth(b.on, *all[i], said[i]) && on;
            offRight += InBoth(b.off, *all[i], off[i]);
        }
        Report("o15", "hudeye 1: a marker, a prompt straight ahead and the corner panels, drawn with the window's viewport, at half their window column in BOTH eyes, to the pixel",
               on && offRight == 0, "marker %s; prompt %s; map %s; ammo %s. The word off: marker %s; prompt %s; map %s; ammo %s", said[0].c_str(), said[1].c_str(),
               said[2].c_str(), said[3].c_str(), off[0].c_str(), off[1].c_str(), off[2].c_str(), off[3].c_str());
    }
    {
        const std::vector<HudPiece> hud = WholeHud();
        const Both unhurt = RunBoth(g, h, s, "o16 unhurt", calm, hud), first = RunBoth(g, h, s, "o16 hurt", hurt, hud),
                   middle = RunBoth(g, h, s, "o16 hurt in its middle", HudFrame{3}, hud);
        int a = 0, c = 0, d = 0, e = 0;
        const std::string sa = Differ(unhurt.on, first.on, a), sc = Differ(unhurt.on, middle.on, c), sd = Differ(unhurt.off, first.off, d),
                          se = Differ(unhurt.on, first.off, e);
        Report("o16", "hudeye 1: hurt or not the SAME picture (a damage effect's pass, an eye's viewport, before the HUD or in its middle), and it's the one an eye's viewport gave before",
               a == 0 && c == 0 && e == 0 && d > 0, "before it: %s; in its middle: %s; against the hurt one with the word off: %s. The word off, hurt against not: %s", sa.c_str(),
               sc.c_str(), se.c_str(), sd.c_str());
    }
    {
        const D3D11_RECT odd{1301, 251, 1399, 349}, across{901, 520, 1103, 580};
        HudPiece one{1200, 1500, 200, 400, kMarker}, two{700, 1300, 500, 600, kPrompt};
        one.cut = &odd, two.cut = &across;
        const Both b = RunBoth(g, h, s, "o17", calm, {one, two});
        std::string a, c, offA, offC;
        const bool oneOn = InBoth(b.on, kMarker, 650, 700, 251, 349, a), twoOn = InBoth(b.on, kPrompt, 450, 552, 520, 580, c);
        const bool oneOff = InBoth(b.off, kMarker, 650, 700, 251, 349, offA), twoOff = InBoth(b.off, kPrompt, 450, 552, 520, 580, offC);
        Report("o17", "hudeye 1: pieces cut by the window's scissor rectangles (1301-1399 and 901-1103): cut at the same place in both eyes, odd edges outward",
               oneOn && twoOn && !oneOff && !twoOff, "%s; %s. The word off: %s; %s", a.c_str(), c.c_str(), offA.c_str(), offC.c_str());
    }
    {
        // Four masks, what each cuts three times as wide: a HUD's own kind twice, one drawn unblended with no colour, one with no render target.
        const Color colours[4] = {kMarker, kPrompt, {0.6f, 0.2f, 1.0f}, kMap};
        const HudPiece::Kind kinds[4] = {HudPiece::kMask, HudPiece::kMask, HudPiece::kMaskBare, HudPiece::kMaskAlone};
        const float lefts[4] = {600, 900, 1200, 200}, tops[4] = {200, 500, 200, 700};
        std::vector<HudPiece> masks;
        for (int i = 0; i < 4; ++i) {
            const UINT ref = static_cast<UINT>(i + 1);
            masks.push_back(With({lefts[i], lefts[i] + 200, tops[i], tops[i] + 200, kBlack}, kinds[i], ref));
            masks.push_back(With({lefts[i] - 200, lefts[i] + 400, tops[i] + 50, tops[i] + 150, colours[i]}, HudPiece::kMasked, ref));
        }
        const Both b = RunBoth(g, h, s, "o18", calm, masks);
        std::string on, off;
        int right = 0, before = 0;
        for (int i = 0; i < 4; ++i) {
            std::string a, c;
            const int left = static_cast<int>(lefts[i]) / 2, top = static_cast<int>(tops[i]) + 50;
            right += InBoth(b.on, colours[i], left, left + 100, top, top + 100, a);
            before += InBoth(b.off, colours[i], left, left + 100, top, top + 100, c);
            on += (i ? "; " : "") + a, off += (i ? "; " : "") + c;
        }
        Report("o18", "hudeye 1: masks in the stencil one after another (one drawn unblended with no colour, one with no render target), each eye's piece cut by its own eye's mask",
               right == 4 && before == 0, "%s. The word off: %s", on.c_str(), off.c_str());
    }
    {
        const std::vector<HudPiece> over{{700, 1300, 850, 900, kPrompt, 0.9f}, {1850, 1950, 40, 140, kMap}};  // its subtitles, the save icon
        HudFrame film;
        film.pictures = Pictures::kFilm;
        HudFrame game = film;
        game.bare = true;
        RunHud(g, h, s, game, over);
        const Picture as = g.pixels;
        const Both plain = RunBoth(g, h, s, "o19", film, over);
        overlay::SetFilm(true);
        const Both flagged = RunBoth(g, h, s, "o19 with the film's flag", film, over);
        overlay::SetFilm(false);
        int a = 0, c = 0;
        const std::string sa = Differ(as, plain.on, a), sc = Differ(as, flagged.on, c);
        Report("o19", "hudeye 1: a film's frame (one picture over the window, its subtitles and the save icon over it) every pixel as the game draws it, the film's flag on or not",
               a == 0 && c == 0 && plain.tookOn == 0 && flagged.tookOn == 0 && Find(plain.on, kFilm, 0, kWidth).count > 1000000, "%s, %d taken; with the flag %s, %d taken",
               sa.c_str(), plain.tookOn, sc.c_str(), flagged.tookOn);
    }
    {
        // The frames of o0 to o8, their pictures drawn from an eye's own this time, so that the HUD's time comes: what they draw has no indices or comes with
        // an eye's viewport. Then a piece by indices with the window's that reads an eye's picture.
        Frame everything;
        everything.alone = everything.reader = everything.hudReader = true;
        g.ownView = h.own.view;
        Picture views[2][2];
        for (int readers = 0; readers < 2; ++readers)
            for (int word = 0; word < 2; ++word) {
                overlay::SetReaders(readers != 0);
                overlay::SetHudEye(word);
                RunFrame(g, s, everything);
                views[readers][word] = g.pixels;
                if (!word)
                    SayFrame(readers ? "o20 the views' passes, fxreaders 1" : "o20 the views' passes", g.pixels);
            }
        g.ownView = nullptr;
        overlay::SetReaders(false);
        HudPiece reader{300, 400, 250, 350, kHudReader};
        reader.ps = h.reader, reader.sheet = g.eyeView;
        const Both b = RunBoth(g, h, s, "o20 a piece reading an eye's picture", calm, {reader});
        int a = 0, c = 0, d = 0;
        const std::string sa = Differ(views[0][0], views[0][1], a), sc = Differ(views[1][0], views[1][1], c), sd = Differ(b.off, b.on, d);
        const Box right = Find(b.on, kHudReader, kEye, kWidth);
        Report("o20",
               "hudeye 1 changes nothing of the views' own passes (the depth of field's two, the tint, the readers) nor of a piece reading an eye's picture (the second "
               "view's: the right half alone)",
               a == 0 && c == 0 && d == 0 && !Find(b.on, kHudReader, 0, kEye).count && Filled(right, 1300, 1400, 250, 350), "%s; fxreaders 1: %s; the reader: %s, at %s", sa.c_str(),
               sc.c_str(), sd.c_str(), Say(right).c_str());
    }
    {
        HudFrame loading;
        loading.pictures = Pictures::kLoading;
        const Both two = RunBoth(g, h, s, "o21 a loading screen's", loading, WholeHud());
        RunBoth(g, h, s, "o21 again", loading, WholeHud());
        const int said = test::g_saidTwoPictures;  // (once a run: o0's own frame says it, the word on from the start)
        test::g_rightAtLeft = false;
        const Both one = RunBoth(g, h, s, "o21 one view", calm, WholeHud());
        test::g_rightAtLeft = true;
        int a = 0, c = 0;
        const std::string sa = Differ(two.off, two.on, a), sc = Differ(one.off, one.on, c);
        Report("o21", "hudeye 1 changes nothing of a frame whose two pictures aren't an eye's own (a loading screen's), said once, nor with one view",
               a == 0 && c == 0 && said == 1 && one.tookOn == 0, "two other pictures: %s, said %d time(s); one view: %s, %d taken", sa.c_str(), said, sc.c_str(), one.tookOn);
    }
    {
        HudPiece text{400, 1600, 700, 740, kPrompt};
        text.count = 1200;
        const Both b = RunBoth(g, h, s, "o22", calm, {text});
        std::string on, off;
        const bool right = InBoth(b.on, text, on), before = InBoth(b.off, text, off);
        Report("o22", "hudeye 1: a text of 1200 indices (past the 600 the pictures are told by) in both eyes", right && !before && b.tookOn == 1 && b.tookOff == 0,
               "%s. The word off: %s", on.c_str(), off.c_str());
    }
    {
        const HudPiece bare = With({1100, 1200, 100, 150, kMap}, HudPiece::kBare), after{1300, 1400, 250, 350, kMarker};
        const Both b = RunBoth(g, h, s, "o23", calm, {{200, 300, 400, 500, kAmmo}, bare, after});
        std::string a, c, offA, offC;
        const bool bareOn = InBoth(b.on, bare, a), afterOn = InBoth(b.on, after, c), bareOff = InBoth(b.off, bare, offA), afterOff = InBoth(b.off, after, offC);
        Report("o23", "hudeye 1: a piece drawn unblended in both eyes, and what comes after it too (not taken for a third picture)", bareOn && afterOn && !bareOff && !afterOff,
               "%s; after it %s. The word off: %s; after it %s", a.c_str(), c.c_str(), offA.c_str(), offC.c_str());
    }
    {
        // The marker's 650-700 of the eye, rows 250-350: at 2 m each eye's copy 20 px toward the other; half its size about the eye's middle 575-600, rows
        // 375-425.
        struct Case {
            float depth, scale;
            int left, right, top, bottom, shift;
            const char* name;
        };
        const Case cases[] = {{2.0f, 1.0f, 650, 700, 250, 350, kShift, "o24 huddepth 2"},
                              {0.0f, 0.5f, 575, 600, 375, 425, 0, "o24 hudscale 0.5"},
                              {2.0f, 0.5f, 575, 600, 375, 425, kShift, "o24 both"}};
        bool all = true, before = false;
        std::string said;
        for (const Case& c : cases) {
            overlay::SetHudDepth(c.depth);
            overlay::SetHudScale(c.scale);
            std::vector<HudPiece> hud = WholeHud();
            std::swap(hud[1], hud[2]);  // (the marker before the glow that surrounds it ...
            hud[1].c = kMarker;
            hud.erase(hud.begin() + 2);  // ... which is left out here: it would change the marker's colour)
            const Both unhurt = RunBoth(g, h, s, c.name, calm, hud), was = RunBoth(g, h, s, (std::string(c.name) + " hurt").c_str(), hurt, hud);
            const auto placed = [&](const Picture& p, std::string& t) {
                const Box l = Find(p, kMarker, 0, kEye), r = Find(p, kMarker, kEye, kWidth);
                t = Say(l) + " and " + Say(r);
                return Filled(l, c.left + c.shift, c.right + c.shift, c.top, c.bottom) &&
                       Filled(r, int(kEye) + c.left - c.shift, int(kEye) + c.right - c.shift, c.top, c.bottom);
            };
            std::string on, off;
            int d = 0;
            const std::string same = Differ(unhurt.on, was.on, d);
            all = placed(unhurt.on, on) && d == 0 && all;
            before = placed(unhurt.off, off) || before;
            said += std::string(said.empty() ? "" : "; ") + (c.name + 4) + ": " + on + " (the word off " + off + "), hurt or not " + same;
        }
        overlay::SetHudDepth(0.0f);
        overlay::SetHudScale(1.0f);
        Report("o24", "hudeye 1 with a depth, a scale and both: the marker where an eye's viewport puts it, hurt or not the same picture", all && !before, "%s", said.c_str());
    }
    {
        HudPiece first{300, 500, 100, 140, kOrange};
        first.count = 1200;
        const std::vector<HudPiece> hud{first, {1300, 1400, 250, 350, kOrange}, {500, 600, 700, 760, kMarker}};
        const Both off = RunBoth(g, h, s, "o25", calm, hud);
        overlay::SetKeepOrange(true);
        const Both kept = RunBoth(g, h, s, "o25 orangemarkers 1", calm, hud);
        overlay::SetKeepOrange(false);
        std::string blue;
        const bool blueThere = InBoth(off.on, hud[2], blue);
        const int left = Find(off.on, kOrange, 0, kWidth).count, leftOff = Find(off.off, kOrange, 0, kWidth).count;
        const Box l = Find(kept.on, kOrange, 0, kEye), r = Find(kept.on, kOrange, kEye, kWidth);
        const int area = 100 * 40 + 50 * 100;
        Report("o25", "hudeye 1: the orange markers taken off in both eyes, one that comes first and long too, the blue left; orangemarkers 1: all there in both",
               left == 0 && leftOff > 0 && blueThere && l.count == area && r.count == area, "%d orange pixels (the word off: %d); the blue %s; kept: %d and %d of %d", left,
               leftOff, blue.c_str(), l.count, r.count, area);
    }
    {
        const Both b = RunBoth(g, h, s, "o26", calm, {{0, 2000, 0, 1000, kBlack, 0.5f}, {1900, 2300, 400, 500, kPrompt}});
        std::string edge, offEdge;
        const bool stops = InBoth(b.on, kPrompt, 950, 1000, 400, 500, edge);
        InBoth(b.off, kPrompt, 950, 1000, 400, 500, offEdge);
        const Color halfLeft{0.1f, 0.0f, 0.0f}, halfRight{0.0f, 0.1f, 0.0f};
        const int once = Find(b.on, halfLeft, 0, kEye).count + Find(b.on, halfRight, kEye, kWidth).count;
        const int onceOff = Find(b.off, halfLeft, 0, kEye).count + Find(b.off, halfRight, kEye, kWidth).count;
        const int whole = int(kWidth * kEye) - 2 * 50 * 100;
        Report("o26", "hudeye 1: a dark over the whole layout darkens every pixel of both eyes once; a piece past the layout's right edge stops at each eye's own",
               once == whole && onceOff < whole && stops, "%d of %d pixels darkened once (the word off: %d, the right eye twice); the piece %s (the word off %s)", once, whole, onceOff,
               edge.c_str(), offEdge.c_str());
    }
    {
        std::vector<HudPiece> menu{{0, 2000, 0, 1000, kBlack, 0.6f}};
        for (int row = 0; row < 5; ++row)
            menu.push_back({700, 960, 365.0f + 40 * row, 385.0f + 40 * row, kPrompt});
        menu.push_back({1040, 1300, 365, 545, kMap});
        HudFrame paused;
        paused.pictures = Pictures::kPaused;
        const Both b = RunBoth(g, h, s, "o27", calm, menu), p = RunBoth(g, h, s, "o27 paused", paused, menu);
        const auto look = [&](const Picture& p, std::string& t) {
            bool good = true;
            for (int e = 0; e < 2; ++e) {
                const int x = e * int(kEye);
                const Box list = Find(p, kPrompt, x, x + int(kEye)), picture = Find(p, kMap, x, x + int(kEye));
                good = good && list.left == x + 350 && list.right == x + 480 && list.top == 365 && list.bottom == 545 && list.count == 5 * 130 * 20 &&
                       Filled(picture, x + 520, x + 650, 365, 545);
                char part[160];
                std::snprintf(part, sizeof(part), "%s%s %d-%d, %s %d-%d", e ? "; right eye " : "left eye ", list.count ? "the list" : "no list", list.left, list.right,
                              picture.count ? "the picture" : "no picture", picture.left, picture.right);
                t += part;
            }
            return good;
        };
        std::string on, off, blurred;
        const bool right = look(b.on, on), before = look(b.off, off), half = look(p.on, blurred);
        Report("o27",
               "hudeye 1: a pause menu's layout (a dark, a list, a picture) whole in both eyes, its middle the eye's (350-650 of 1000), the eyes' pictures behind it "
               "from an eye square or from one half its size (the game's own blur)",
               right && half && !before, "%s; from half size: %s. The word off: %s", on.c_str(), blurred.c_str(), off.c_str());
    }
    {
        const std::vector<HudPiece> hud = WholeHud();
        Sleep(1050);
        overlay::NewFrame();  // (what came before said, and out of the count)
        const auto second = [&](int word, const HudFrame& f, unsigned (&said)[3]) {
            overlay::SetHudEye(word);
            RunHud(g, h, s, f, hud);
            Sleep(1050);
            const size_t from = test::g_log.size();
            overlay::NewFrame();
            said[0] = said[1] = 0, said[2] = 12345;
            for (size_t i = from; i < test::g_log.size(); ++i)
                if (test::g_log[i].rfind("Overlay: last second ", 0) == 0 && test::g_log[i].find("HUD draws in the left eye") != std::string::npos)
                    sscanf_s(test::g_log[i].c_str(), "Overlay: last second %u HUD draws in the left eye, %u copied into the right; %u came with the window's viewport, laid",
                             &said[0], &said[1], &said[2]);
        };
        unsigned a[3], c[3], d[3];
        second(1, calm, a);
        second(1, hurt, c);
        second(0, calm, d);
        overlay::SetHudEye(1);
        overlay::LogNextFrame();
        overlay::NewFrame();
        const size_t from = test::g_log.size();
        RunHud(g, h, s, calm, hud);
        const int tail = CountLog(from, "(laid into the eye's square: hudeye)");
        overlay::SetHudEye(0);
        const unsigned all = static_cast<unsigned>(hud.size());
        Report("o28", "the second's line says how many were laid: all of them unhurt, none hurt (the effect's pass counted with them); the word off, as it was; \"tail\" a line each",
               a[0] == all && a[1] == all && a[2] == all && c[0] == all + 1 && c[1] == all + 1 && c[2] == 0 && d[0] == all && d[1] == all && d[2] == 12345 && tail == int(all),
               "unhurt %u, %u, laid %u; hurt %u, %u, laid %u; the word off %u, %u, %s; %d \"tail\" lines of %u", a[0], a[1], a[2], c[0], c[1], c[2], d[0], d[1],
               d[2] == 12345 ? "nothing of laying" : "SAID laid", tail, all);
    }
    {
        // A loading screen's pieces: the mission's picture in the middle of the window, a text over it, the save icon.
        const std::vector<HudPiece> over{{733, 1267, 350, 650, kMap}, {760, 900, 600, 630, kPrompt, 0.9f}, {1915, 1960, 70, 90, kPrompt}};
        struct Case {
            const char* name;
            Pictures pictures;
            int effectAt, count;
        };
        const Case cases[] = {{"a level", Pictures::kLevel, -1, 2}, {"hurt", Pictures::kLevel, 0, 2}, {"the pause menu", Pictures::kPaused, -1, 2}, {"a film", Pictures::kFilm, -1, 1},
                              {"a loading screen", Pictures::kNone, -1, 0}};
        int wrong = 0, blurWrong = 0;
        std::string said;
        for (const Case& c : cases) {
            HudFrame f;
            f.pictures = c.pictures, f.effectAt = c.effectAt;
            int counted[2];
            for (int word = 0; word < 2; ++word) {
                overlay::SetHudEye(word);
                RunHud(g, h, s, f, over);
                counted[word] = overlay::LastFramePictures();
                wrong += counted[word] != c.count;
                blurWrong += overlay::LastFrameBlurred();  // (not watched: never said)
                const Picture plain = g.pixels;
                overlay::WatchBlur(true);
                RunHud(g, h, s, f, over);
                overlay::WatchBlur(false);
                int apart = 0;
                Differ(plain, g.pixels, apart);
                blurWrong += overlay::LastFrameBlurred() != (c.pictures == Pictures::kPaused);
                blurWrong += apart != 0;
            }
            char one[96];
            std::snprintf(one, sizeof(one), "%s%s %d and %d", said.empty() ? "" : ", ", c.name, counted[0], counted[1]);
            said += one;
        }
        overlay::SetHudEye(0);
        Report("o33b", "the pause menu's blur told by the pictures alone (LastFrameBlurred, src/gearsounds.cpp's pause with no gun drawn), hudeye 0 and 1: under the pause "
                       "menu only, never unwatched, and nothing drawn differently for it", blurWrong == 0, "%d wrong", blurWrong);
        HudFrame load;
        load.pictures = Pictures::kNone;
        HudFrame game = load;
        game.bare = true;
        RunHud(g, h, s, game, over);
        const Picture as = g.pixels;
        const Both b = RunBoth(g, h, s, "o33 a loading screen", load, over);
        int a = 0, c = 0;
        const std::string sa = Differ(as, b.off, a), sc = Differ(as, b.on, c);
        Report("o33", "the frame's count of pictures the same with hudeye 0 and 1: two in a level's and over the pause menu's blur, one in a film's, none in a loading screen's, "
                      "itself drawn as the game draws it",
               wrong == 0 && a == 0 && c == 0 && b.tookOff == 0 && b.tookOn == 0 && Find(b.on, kMap, 0, kWidth).count > 100000, "%s; the loading screen: %s, with the word %s, %d and %d taken",
               said.c_str(), sa.c_str(), sc.c_str(), b.tookOff, b.tookOn);
    }
    {
        // The menu's dark, its list, its orange header and, beside the header, a piece of its own that isn't orange.
        const std::vector<HudPiece> menu{{0, 2000, 0, 1000, kBlack, 0.6f}, {700, 960, 365, 385, kPrompt}, {1040, 1300, 330, 350, kOrange}, {1040, 1300, 352, 362, kMap}};
        HudFrame paused;
        paused.pictures = Pictures::kPaused;
        overlay::SetSoldier(true);
        const Both p = RunBoth(g, h, s, "o34", paused, menu);
        std::string header, beside;
        const bool whole = InBoth(p.on, menu[2], header) && InBoth(p.on, menu[3], beside);
        const int offOrange = Find(p.off, kOrange, 0, kWidth).count, offBeside = Find(p.off, kMap, 0, kWidth).count;
        // The main menu reached from a mission: no soldier, its pictures sharp; told by menustate.h.
        overlay::SetSoldier(false);
        menustate::g_upNow = true, menustate::g_lookedAt = GetTickCount64() + 60000;
        HudFrame sharp;
        const Both m = RunBoth(g, h, s, "o34b", sharp, menu);
        menustate::g_upNow = false;
        std::string mHeader, mBeside;
        const bool mWhole = InBoth(m.on, menu[2], mHeader) && InBoth(m.on, menu[3], mBeside);
        const int mOff = Find(m.off, kOrange, 0, kWidth).count;
        Report("o34b", "any other menu (menustate::Up: the main menu reached from a mission, no soldier, nothing blurred): its orange titles and what is beside them whole, hudeye 0 and 1",
               mWhole && mOff > 1000, "the header %s; beside it %s; the word off: %d orange pixels", mHeader.c_str(), mBeside.c_str(), mOff);
        // The pause menu of Comrades as its pictures of 2026-12-16 have it (build\survey\hudeye_1216\pause_fixed_zoom.png, hud_1216_menu_both.png), its places kept to
        // each other and drawn larger, the orange bar 330 px wide in an eye: the lit row, LOAD LAST CHECKPOINT, the bar with its black words, DIFFICULTY's box and
        // the mission's picture under them. There the bar was gone, and with it the rows' ends (CHECKP...) and the box's left end, all within 40 px of it.
        const Color kBox{0.2f, 0.5f, 0.7f}, kArt{0.4f, 0.4f, 0.4f};
        const std::vector<HudPiece> comrades{{0, 2000, 0, 1000, kBlack, 0.6f}, {204, 774, 330, 360, kPrompt},  {216, 766, 366, 386, kMarker}, {790, 1450, 334, 406, kOrange},
                                             {860, 1300, 350, 390, kBlack},    {1494, 1788, 330, 380, kBox}, {752, 1788, 416, 636, kArt}};
        struct Case {
            const char* name;
            Pictures pictures;
            bool soldier, told, cut;
        };
        const Case cases[] = {{"the pause menu", Pictures::kPaused, true, false, false},
                              {"... told by menustate.h", Pictures::kPaused, true, true, false},
                              {"OPTIONS, its pictures sharp", Pictures::kLevel, true, true, false},
                              {"the main menu from a mission", Pictures::kLevel, false, true, false},
                              {"... blurred", Pictures::kPaused, false, true, false},
                              {"told by nothing, as on 12-16", Pictures::kLevel, true, false, true}};
        std::string wrongs, asThen;
        for (const Case& c : cases) {
            overlay::SetSoldier(c.soldier);
            menustate::g_upNow = c.told;
            HudFrame f;
            f.pictures = c.pictures;
            const Both b = RunBoth(g, h, s, "o34c", f, comrades);
            menustate::g_upNow = false;
            std::string row, checkpoint, words, box, art;
            bool all = InBoth(b.on, comrades[1], row) && InBoth(b.on, comrades[2], checkpoint) && InBoth(b.on, comrades[4], words) && InBoth(b.on, comrades[5], box) &&
                       InBoth(b.on, comrades[6], art);
            for (int eye = 0; eye < 2; ++eye) {
                const Box bar = Find(b.on, kOrange, eye * int(kEye), (eye + 1) * int(kEye));
                all &= bar.left == eye * int(kEye) + 395 && bar.right == bar.left + 330 && bar.top == 334 && bar.bottom == 406 && bar.count == 330 * 72 - 220 * 40;
                if (c.cut && !eye) {
                    const Box lit = Find(b.on, kPrompt, 0, kEye), load = Find(b.on, kMarker, 0, kEye), difficulty = Find(b.on, kBox, 0, kEye);
                    asThen = "the bar " + Say(bar) + ", the lit row " + Say(lit) + ", CHECKPOINT's " + Say(load) + ", DIFFICULTY's box " + Say(difficulty);
                    if (bar.count || lit.right >= 387 || load.right >= 383 || difficulty.left <= 747)
                        wrongs += " (12-16's fault not made again)";
                }
            }
            if (all == c.cut)
                wrongs += std::string(" ") + c.name;
        }
        Report("o34c", "the pause menu's picture of 2026-12-16 again, by its own numbers: the orange bar 330 px wide with its black words, LOAD LAST CHECKPOINT, the lit row, DIFFICULTY's box and "
                       "the mission's picture whole in both eyes; so in OPTIONS and in the main menu; told by nothing they are cut as they were then",
               wrongs.empty(), "wrong:%s; as then: %s", wrongs.empty() ? " none" : wrongs.c_str(), asThen.c_str());
        overlay::SetSoldier(true);
        // The level again, a marker there: taken off, the blue one left. And in a death, drawn over the same blur with no soldier.
        const std::vector<HudPiece> hud{{1300, 1400, 250, 350, kOrange}, {500, 600, 700, 760, kMarker}};
        const Both l = RunBoth(g, h, s, "o34 the level after", calm, hud);
        overlay::SetSoldier(false);
        const Both dead = RunBoth(g, h, s, "o34 a death", paused, hud);
        std::string blue, deadBlue;
        const bool blueThere = InBoth(l.on, hud[1], blue) && InBoth(dead.on, hud[1], deadBlue);
        const int left = Find(l.on, kOrange, 0, kWidth).count, leftDead = Find(dead.on, kOrange, 0, kWidth).count;
        Report("o34", "hudeye 1: the pause menu's own orange header whole in both eyes, with what is beside it; a marker's orange still taken off in the level after it, and in a "
                      "death over the same blur",
               whole && offOrange == 0 && offBeside == 0 && left == 0 && leftDead == 0 && blueThere,
               "the header %s; beside it %s (the word off: %d and %d pixels of them left, put back to the blur as before); the level after: %d orange pixels, the blue %s; a death: %d, the "
               "blue %s",
               header.c_str(), beside.c_str(), offOrange, offBeside, left, blue.c_str(), leftDead, deadBlue.c_str());
    }
    {
        // The game's camera 65 degrees high, its layer twice as wide; the head turned 14 degrees left and 6 down of it, the eyes' pictures 105.88 degrees.
        const float half = std::tan(105.88f / 2 / 57.2957795f), gameHalf = std::tan(32.5f / 57.2957795f);
        const float yaw = 14.0f / 57.2957795f, pitch = -6.0f / 57.2957795f;
        const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
        const float view[16] = {cy, 0, -sy, 0, sy * sp, cp, cy * sp, 0, sy * cp, -sp, cy * cp, 0, 0, 0, 0, 1};
        const float projection[16] = {1 / half, 0, 0, 0, 0, 1 / half, 0, 0, 0, 0, -1, -0.06f, 0, 0, -1, 0};
        const float right[3] = {1, 0, 0}, up[3] = {0, 1, 0}, ahead[3] = {0, 0, -1};
        const bool made = jethud::LayerFor(view, projection, right, up, ahead, gameHalf, 2.0f, jethud::g_testLayer.to[0]) &&
                          jethud::LayerFor(view, projection, right, up, ahead, gameHalf, 2.0f, jethud::g_testLayer.to[1]);
        // Two marks (by the window's columns; half of them in an eye's square), one see-through, and a blue one far from both.
        const std::vector<HudPiece> hud{{1080, 1160, 380, 460, kOrange}, {300, 380, 560, 640, kOrange, 0.5f}, {500, 600, 860, 920, kMarker}};
        jethud::g_haveLayer = made;
        const Both b = RunBoth(g, h, s, "o35", calm, hud);
        jethud::g_haveLayer = false;
        const Both none = RunBoth(g, h, s, "o35 no layer", calm, hud);
        // Where a mark's middle is to be: its direction in the game's camera, through the head's view.
        const auto wanted = [&](const HudPiece& q, float& x, float& y) {
            const float nx = (q.x0 + q.x1) / 2 / float(kWidth) * 2 - 1, ny = 1 - (q.y0 + q.y1) / 2 / float(kEye) * 2;
            const float d[3] = {nx * gameHalf * 2, ny * gameHalf, -1};
            const float v[3] = {view[0] * d[0] + view[1] * d[1] + view[2] * d[2], view[4] * d[0] + view[5] * d[1] + view[6] * d[2], view[8] * d[0] + view[9] * d[1] + view[10] * d[2]};
            x = (v[0] / -v[2] / half + 1) * kEye / 2, y = (1 - v[1] / -v[2] / half) * kEye / 2;
        };
        // What differs from the picture with no layer: the marks laid, and nothing else.
        const auto marks = [&](int from, float x, float y, int reach, int& changed) {
            float sx = 0, sy2 = 0, n = 0;
            changed = 0;
            for (int py = 0; py < int(kEye); ++py)
                for (int px = from; px < from + int(kEye); ++px) {
                    const size_t i = (size_t(py) * kWidth + px) * 4;
                    if (std::memcmp(&b.on[i], &none.on[i], 3) == 0)
                        continue;
                    ++changed;
                    if (std::fabs(px + 0.5f - from - x) < reach && std::fabs(py + 0.5f - y) < reach)
                        sx += px + 0.5f - from, sy2 += py + 0.5f, n += 1;
                }
            return std::array<float, 3>{n ? sx / n : -1, n ? sy2 / n : -1, n};
        };
        bool all = made;
        std::string said;
        for (int e = 0; e < 2; ++e) {
            float inMarks = 0;
            int changed = 0;
            for (int i = 0; i < 2; ++i) {
                float x, y;
                wanted(hud[i], x, y);
                const auto m = marks(e * int(kEye), x, y, 60, changed);
                inMarks += m[2];
                all = all && m[2] > 200 && std::fabs(m[0] - x) < 1.5f && std::fabs(m[1] - y) < 1.5f;
                char t[160];
                std::snprintf(t, sizeof(t), "%s%s %.1f,%.1f of %.1f,%.1f (%.0f px)", said.empty() ? "" : "; ", e ? "right" : "left", m[0], m[1], x, y, m[2]);
                said += t;
                // Its middle's colour: the orange as it was blended, over the picture there.
                const size_t at = (size_t(y) * kWidth + e * kEye + size_t(x)) * 4;
                const float cover = hud[i].alpha;
                const float c[3] = {kOrange.r, kOrange.g, kOrange.b};
                for (int k = 0; k < 3; ++k)
                    all = all && std::fabs(b.on[at + k] - (255 * c[k] * cover + none.on[at + k] * (1 - cover))) < 4.0f;
            }
            all = all && inMarks == changed;
        }
        std::string blue;
        const bool blueThere = InBoth(b.on, hud[2], blue);
        const int left = Find(none.on, kOrange, 0, kWidth).count;
        Report("o35", "the jet's target boxes laid where the game's camera saw them, in both eyes, solid and see-through, nothing else changed; no layer: the orange taken off as in o25",
               all && blueThere && left == 0, "%s; the blue %s; no layer: %d orange pixels", said.c_str(), blue.c_str(), left);
    }
    Report("o29", "the game's viewport, scissor rectangles, rasterizer state and targets as they were after every piece above, taken or not", g_stateLost == 0 && g_piecesDrawn > 100,
           "%d of %d pieces left something else", g_stateLost, g_piecesDrawn);
    {
        // The window drawn over with its one picture: the middle of the left eye's (no session: no head's pose), in a 16:9 shape squeezed into the window's 2:1.
        const float angle = std::atan(1200.0f / 906.2271f);  // (half of the owner's 105.88 degrees)
        const XrFovf fov{-angle, angle, angle, -angle};
        const std::vector<HudPiece> ahead{{960, 1040, 480, 520, kPrompt}};
        const auto stream = [&](int word, const HudFrame& f, const char* name) {
            overlay::SetHudEye(word);
            RunHud(g, h, s, f, ahead);
            streamview::DrawIdle(g.device, g.window, fov);
            ReadBack(g);
            if (!word)
                SayFrame(name, g.pixels);
            return g.pixels;
        };
        const Picture on = stream(1, calm, ""), onHurt = stream(1, hurt, ""), off = stream(0, calm, "o30"), offHurt = stream(0, hurt, "o30 hurt");
        overlay::SetHudEye(0);
        const auto middle = [](const Box& b) { return b.count > 400 && std::abs(b.left + b.right - int(kWidth)) <= 4 && std::abs(b.top + b.bottom - int(kEye)) <= 4; };
        const Box here = Find(on, kPrompt, 0, kWidth), was = Find(off, kPrompt, 0, kWidth);
        int d = 0, e = 0;
        const std::string same = Differ(on, onHurt, d), jumped = Differ(off, offHurt, e);
        Report("o30", "hudeye 1: the window's one picture of it (src/streamview.cpp): what's straight ahead in its middle, hurt or not the same picture",
               middle(here) && d == 0 && !middle(was) && e > 0, "%s; hurt or not %s. The word off: %s; hurt or not %s", Say(here).c_str(), same.c_str(), Say(was).c_str(),
               jumped.c_str());
    }
    {
        HudPiece letters{300, 400, 250, 350, kPrompt};
        letters.ps = h.letters, letters.sheet = h.font.view;
        const Both b = RunBoth(g, h, s, "o31", calm, {letters});
        std::string on, off;
        const bool right = InBoth(b.on, letters, on), before = InBoth(b.off, letters, off);
        Report("o31",
               "hudeye 1: letters on a sheet half an eye square (one channel of 8 bits: the game's 1024 with a 2048 px eye) in both eyes, not taken for the second view's own pass",
               right && !before, "%s. The word off: %s", on.c_str(), off.c_str());
    }
    {
        HudPiece bare{1300, 1400, 250, 350, kMarker};
        bare.indices = false;
        const D3D11_VIEWPORT part{300.0f, 200.0f, 700.0f, 500.0f, 0.0f, 1.0f};
        HudPiece own{500, 1500, 250, 750, kMarker};
        own.own = &part;
        const HudPiece aside = With({200, 600, 250, 350, kMarker}, HudPiece::kAside);
        const size_t from = test::g_log.size();
        const Both noIndices = RunBoth(g, h, s, "o32 no indices", calm, {bare}), itsOwn = RunBoth(g, h, s, "o32 a viewport of its own", calm, {own});
        RunBoth(g, h, s, "o32 no indices again", calm, {bare});
        RunBoth(g, h, s, "o32 a viewport of its own again", calm, {own});
        const int saidBare = CountLog(from, "came with the window's viewport and no indices"), saidOwn = CountLog(from, "came with a viewport of its own");
        overlay::SetHudEye(1);
        const int tookOn = RunHud(g, h, s, calm, {aside}), drawsOn = g_cardDraws;
        overlay::SetHudEye(0);
        const int tookOff = RunHud(g, h, s, calm, {aside}), drawsOff = g_cardDraws;
        int a = 0, c = 0;
        const std::string sa = Differ(noIndices.off, noIndices.on, a), sc = Differ(itsOwn.off, itsOwn.on, c);
        const Box in = Find(itsOwn.on, kMarker, 0, kWidth);
        Report("o32", "hudeye 1 leaves alone what isn't the HUD's onto the window: a draw with no indices (as before) or with its own viewport (as the game's), each said once; one into a picture of its own drawn once",
               a == 0 && c == 0 && saidBare == 1 && saidOwn == 1 && itsOwn.tookOn == 0 && Filled(in, 475, 825, 325, 575) && tookOn == 0 && drawsOn == 1,
               "no indices: %s, said %d time(s); its own viewport: %s, at %s, %d taken, said %d time(s); into its own picture: %d draw(s), %d taken (the word off: %d, %d taken)",
               sa.c_str(), saidBare, sc.c_str(), Say(in).c_str(), itsOwn.tookOn, saidOwn, drawsOn, tookOn, drawsOff, tookOff);
    }
    {
        // The main menu after EXIT TO MENU, at the places it had on 2026-11-18 at 21:19 (MAIN / CAMPAIGN and its three rows, the mission's picture over the seam,
        // BACK under them), the VR view still on, the player's soldier gone. Behind a question of its own it's blurred like the pause menu: half the size.
        const HudPiece list{780, 924, 410, 452, kPrompt}, mission{930, 1230, 408, 562, kMap}, back{776, 814, 610, 624, kAmmo};
        const std::vector<HudPiece> menu{list, mission, back};
        const auto whole = [&](const Picture& p, std::string& t) {
            int n = 0;
            const char* const names[3] = {"the list ", "; the mission's picture ", "; BACK "};
            const HudPiece* const pieces[3] = {&list, &mission, &back};
            for (int i = 0; i < 3; ++i) {
                std::string one;
                n += InBoth(p, *pieces[i], one);
                t += names[i] + one;
            }
            return n;
        };
        HudFrame question;
        question.pictures = Pictures::kPaused;
        const Both alive = RunBoth(g, h, s, "o27b a HUD", calm, WholeHud());
        test::g_soldier = false;
        const Both square = RunBoth(g, h, s, "o27b", calm, menu), half = RunBoth(g, h, s, "o27b behind a question", question, menu),
                   dead = RunBoth(g, h, s, "o27b a HUD with no soldier", calm, WholeHud());
        test::g_rightAtLeft = false;
        const Both flat = RunBoth(g, h, s, "o27b one view", calm, menu);
        test::g_rightAtLeft = true;
        test::g_soldier = true;
        std::string on, behind, off;
        const int right = whole(square.on, on), blurred = whole(half.on, behind), before = whole(square.off, off);
        int a = 0, c = 0;
        const std::string sa = Differ(alive.on, dead.on, a), sc = Differ(flat.off, flat.on, c);
        Report("o27b",
               "hudeye 1: the main menu reached from a mission (the VR view still on, no soldier) whole in both eyes, behind a question of its own too; a HUD with no soldier (a "
               "death) as with one; the flat main menu of the game's start, one view, as the game draws it",
               right == 3 && blurred == 3 && before == 0 && a == 0 && dead.tookOn == alive.tookOn && c == 0 && flat.tookOn == 0,
               "%s; behind a question %d of 3 whole; no soldier: %s; one view: %s, %d taken. The word off: %s", on.c_str(), blurred, sa.c_str(), sc.c_str(), flat.tookOn,
               off.c_str());
    }
    {
        const size_t from = test::g_log.size();
        overlay::SetHudEye(1);
        overlay::SetHudEye(1);  // (weapon.txt read again, the word still there)
        const int lines = static_cast<int>(test::g_log.size() - from), word = CountLog(from, "(hudeye 1)");
        const int hud = CountLog(from, "Overlay: the HUD and the pause menu"), menu = CountLog(from, "the main menu when it's reached from a mission"),
                  mouse = CountLog(from, "the menus' mouse stays where it was");
        overlay::SetHudEye(0);
        const int off = CountLog(from, "as before (hudeye 0)");
        Report("o28b", "the log's line as \"hudeye 1\" goes on names what it lays, the main menu reached from a mission too, and says the menus' mouse stays; once, and once off again",
               lines == 1 && word == 1 && hud == 1 && menu == 1 && mouse == 1 && off == 1,
               "%d line(s): the word's %d, the HUD and the pause menu %d, the main menu %d, the mouse %d; off %d", lines, word, hud, menu, mouse, off);
    }
    HudPlaceRows(g, s, h);
    MenuRows(g, s, h);
    for (Sheet* sh : {&h.own, &h.half, &h.other, &h.font})
        Drop(*sh);
    for (IUnknown* u : {static_cast<IUnknown*>(h.piece), static_cast<IUnknown*>(h.mask), static_cast<IUnknown*>(h.effect), static_cast<IUnknown*>(h.letters),
                        static_cast<IUnknown*>(h.reader), static_cast<IUnknown*>(h.alpha), static_cast<IUnknown*>(h.add), static_cast<IUnknown*>(h.tint),
                        static_cast<IUnknown*>(h.noColour), static_cast<IUnknown*>(h.flat), static_cast<IUnknown*>(h.write), static_cast<IUnknown*>(h.test),
                        static_cast<IUnknown*>(h.cut), static_cast<IUnknown*>(h.dsv), static_cast<IUnknown*>(h.depth), static_cast<IUnknown*>(h.asideView),
                        static_cast<IUnknown*>(h.aside)})
        u->Release();
    Defaults();
}

}  // namespace

// ---- o48 ----
// How many pixels of an eye's half aren't that colour.
int NotThat(const Gpu& g, int eye, const Color& c) {
    int n = 0;
    for (int y = 0; y < static_cast<int>(kEye); ++y)
        for (int x = 0; x < static_cast<int>(kEye); ++x)
            n += !Is(g, eye * static_cast<int>(kEye) + x, y, c);
    return n;
}
void CoverRows(Gpu& g, const Shaders& s) {
    // Straight ahead 80 px inward of each picture's middle and 100 px up of it: so big that it still covers, 1 + 2 x 101 / 1000 = 1.202.
    views::g_movedOut = 0.08f, views::g_movedDown = 0.1f;
    const float k = 1.202f;
    Defaults();
    overlay::SetHudDepth(0.0f);
    const auto edges = [&](const char* id, const char* what, const Color& c) {
        // The tint's piece, 400..500 across and 450..550 down an eye's picture: about (580, 400) in the left eye, (420, 400) in the right, k times as big.
        const int l0 = static_cast<int>(std::lround(580 - 100 * k)), l1 = 580, r0 = static_cast<int>(std::lround(420 - 100 * k)), r1 = 420, t = static_cast<int>(std::lround(400 - 50 * k)),
                  b = static_cast<int>(std::lround(400 + 50 * k));
        ReportAll(g, id, what,
                  {{l0 + 3, 400, c, "left eye, its left edge"}, {l0 - 3, 400, kLeftPicture, "left of it"}, {l1 - 3, 400, c, "its right edge"}, {l1 + 3, 400, kLeftPicture, "right of it"},
                   {540, t + 3, c, "its top"}, {540, t - 3, kLeftPicture, "above it"}, {540, b - 3, c, "its foot"}, {540, b + 3, kLeftPicture, "below it"},
                   {1000 + r0 + 3, 400, c, "right eye, its left edge"}, {1000 + r0 - 3, 400, kRightPicture, "left of it"}, {1000 + r1 - 3, 400, c, "its right edge"},
                   {1000 + r1 + 3, 400, kRightPicture, "right of it"}, {1360, t + 3, c, "its top"}, {1360, t - 3, kRightPicture, "above it"}, {1360, b - 3, c, "its foot"},
                   {1360, b + 3, kRightPicture, "below it"}});
    };
    Frame tint;
    tint.clear = tint.distance = tint.hud = tint.edges = false;
    g_bigger.clear();
    RunFrame(g, s, tint);
    edges("o48a", "an effect both views draw over their pictures: about straight ahead in both eyes, not at the same place of each", kTint1);
    {
        const int told = static_cast<int>(std::count_if(g_bigger.begin(), g_bigger.end(), [&](float b) { return std::fabs(b - k) < 0.0005f; }));
        Report("o48b", "the drops' pattern told how much bigger, for its two draws alone (one each eye), and nothing after", told == 2 && lensround::detail::t_bigger == 1.0f && g_bigger.size() == 4,
               "%d of %zu draws told", told, g_bigger.size());
    }
    // Over the whole picture.
    const auto whole = [&](bool first, bool second, bool window, const Color& c, int frames) {
        for (int i = 0; i < frames; ++i) {
            const float black[4] = {0, 0, 0, 1};
            g.ctx->ClearRenderTargetView(g.rtv, black);
            Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kLeftPicture, false, false, 6);
            if (first)
                Quad(g, s.tint, Vp::Eye, -1.0f, 1.0f, -1.0f, 1.0f, c, true, false, 24);
            Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kRightPicture, false, false, 6);
            if (second)
                Quad(g, s.tint, window ? Vp::Window : Vp::Eye, -1.0f, window ? 0.0f : 1.0f, -1.0f, 1.0f, c, true, false, 24);
            overlay::FinishFrame(nullptr);
            overlay::NewFrame();
        }
        ReadBack(g);
    };
    whole(true, true, false, kTint1, 1);
    const int both[2] = {NotThat(g, 0, kTint1), NotThat(g, 1, kTint1)};
    whole(false, true, false, kTint1, 1);  // (drawn once both pictures are there, by no view: the HUD's time)
    const int hud[2] = {NotThat(g, 0, kTint1), NotThat(g, 1, kTint1)};
    overlay::SetHold(true);
    whole(true, false, false, kTint0, 5);
    const int held[2] = {NotThat(g, 0, kTint0), NotThat(g, 1, kTint0)};
    Report("o48c", "over the whole picture: no pixel of either eye left out, drawn by both views, with the HUD (the blood), or by the first view alone (held for the right eye)",
           !both[0] && !both[1] && !hud[0] && !hud[1] && !held[0] && !held[1], "%d %d, %d %d, %d %d px bare", both[0], both[1], hud[0], hud[1], held[0], held[1]);
    // The first view's alone, a piece of it: the same place as with both.
    Defaults();
    overlay::SetHudDepth(0.0f);
    overlay::SetHold(true);
    for (int i = 0; i < 5; ++i) {
        const float black[4] = {0, 0, 0, 1};
        g.ctx->ClearRenderTargetView(g.rtv, black);
        Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kLeftPicture, false, false, 6);
        Quad(g, s.alone, Vp::Eye, Nx(400), Nx(500), Ny(550), Ny(450), kAlone0, true, false, 24);
        Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kRightPicture, false, false, 6);
        overlay::FinishFrame(nullptr);
        overlay::NewFrame();
    }
    ReadBack(g);
    edges("o48d", "one the first view alone draws, held for the right eye: likewise", kAlone0);
    // The HUD's own pieces go by their own rule, and what reads a picture stays with what it reads.
    Defaults();
    overlay::SetHudDepth(0.0f);
    overlay::SetReaders(true);
    Frame others;
    others.clear = others.distance = others.tint = others.edges = false, others.reader = true;
    RunFrame(g, s, others);
    ReportAll(g, "o48e", "the HUD about straight ahead at its own size; an effect that reads its view's picture where it was",
              {{333, 400, kHud, "left HUD's left"}, {327, 400, kLeftPicture, "left of it"}, {427, 400, kHud, "its right"}, {433, 400, kLeftPicture, "right of it"}, {1173, 400, kHud, "right HUD's left"},
               {1167, 400, kRightPicture, "left of it"}, {103, 300, kReader0, "left reader"}, {97, 300, kLeftPicture, "left of it"}, {1103, 300, kReader1, "right reader"}, {1097, 300, kRightPicture, "left of it"}});
    // Said once for each effect; the word off.
    int said = 0;
    for (const std::string& l : test::g_log)
        said += l.find("laid about straight ahead in each eye: 80 px inward, 100 px up, 1.202 as big") != std::string::npos;
    lensfitrun::g_whole = false;
    Defaults();
    overlay::SetHudDepth(0.0f);
    RunFrame(g, s, tint);
    lensfitrun::g_whole = true;
    ReportAll(g, "o48f", "\"lensfit 1 1 0\": where the game has it in each picture",
              {{403, 500, kTint1, "left"}, {397, 500, kLeftPicture, "left of it"}, {497, 452, kTint1, "its corner"}, {1403, 500, kTint1, "right"}, {1397, 500, kRightPicture, "left of it"}});
    Report("o48g", "each effect said once", said >= 1 && said <= 2, "%d lines", said);
    views::g_movedOut = views::g_movedDown = 0.0f;
    Defaults();
}

// ---- o49 ----
void ResizeRows(Gpu& g, const Shaders& s) {
    WNDCLASSA wc{};
    wc.lpfnWndProc = DefWindowProcA, wc.hInstance = GetModuleHandleA(nullptr), wc.lpszClassName = "overlaytest_o49";
    RegisterClassA(&wc);
    const HWND hidden = CreateWindowA(wc.lpszClassName, "", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);  // (never shown)
    IDXGIDevice* dxgi = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory* factory = nullptr;
    IDXGISwapChain* swap = nullptr;
    DXGI_SWAP_CHAIN_DESC d{};
    d.BufferDesc.Width = kWidth, d.BufferDesc.Height = kEye, d.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1, d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT, d.BufferCount = 2, d.OutputWindow = hidden, d.Windowed = TRUE;
    if (!hidden || FAILED(g.device->QueryInterface(IID_PPV_ARGS(&dxgi))) || FAILED(dxgi->GetAdapter(&adapter)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateSwapChain(g.device, &d, &swap)) || !swap) {
        Skip("o49", "no swap chain on the software card here");
        return;
    }
    ID3D11Texture2D* const window = g.window;
    ID3D11RenderTargetView* const rtv = g.rtv;
    const auto take = [&] {  // the game's own two, as it makes them after a change
        g.window = nullptr, g.rtv = nullptr;
        return SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(&g.window))) && SUCCEEDED(g.device->CreateRenderTargetView(g.window, nullptr, &g.rtv));
    };
    const auto let = [&] {  // ... and lets go of before one
        g.ctx->OMSetRenderTargets(0, nullptr, nullptr);
        g.rtv->Release(), g.window->Release();
        g.rtv = nullptr, g.window = nullptr;
    };
    const auto change = [&](UINT wide, UINT high) { return swap->ResizeBuffers(2, wide, high, DXGI_FORMAT_R8G8B8A8_UNORM, 0); };
    // A frame up to the HUD's first piece, or up to an effect of the first view's.
    const auto begun = [&](bool effect) {
        Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kLeftPicture, false, false, 6);
        if (effect) {
            Quad(g, s.alone, Vp::Eye, Nx(800), Nx(900), Ny(400), Ny(300), kAlone0, true, false, 24);
            return;
        }
        Quad(g, s.picture, Vp::Window, -1.0f, 0.0f, -1.0f, 1.0f, kRightPicture, false, false, 6);
        Quad(g, s.hud, Vp::Eye, Nx(250), Nx(350), Ny(600), Ny(400), kHud, true, false, 6);
    };
    Defaults();
    overlay::SetHudDepth(0.0f);
    bool ok = take();
    HRESULT was[2] = {}, now[2] = {}, back[2] = {};
    bool after[2] = {};
    for (int effect = 0; ok && effect < 2; ++effect) {
        overlay::SetHold(effect != 0);
        Frame alone;
        alone.alone = effect != 0;
        for (int i = 0; i < 4; ++i)
            RunFrame(g, s, alone);  // (an effect is held from the fourth frame on)
        begun(effect != 0);
        let();
        was[effect] = change(1800, 900);
        overlay::BeforeResize();
        now[effect] = change(1800, 900);
        overlay::NewFrame();
        back[effect] = change(kWidth, kEye);
        ok = take();
        for (int i = 0; ok && i < 5; ++i)
            RunFrame(g, s, alone);
        after[effect] = ok && Is(g, 300, 500, kHud) && Is(g, 1300, 500, kHud) && Is(g, 100, 500, kLeftPicture) && Is(g, 1100, 500, kRightPicture) &&
                        (!effect || (Is(g, 850, 350, kAlone0) && Is(g, 1850, 350, kAlone0)));
    }
    Report("o49a", "a change of size in the middle of the HUD, and with an effect held for the right eye: refused as it was, done once they're let go; the frames after as before",
           was[0] == DXGI_ERROR_INVALID_CALL && was[1] == DXGI_ERROR_INVALID_CALL && SUCCEEDED(now[0]) && SUCCEEDED(now[1]) && SUCCEEDED(back[0]) && SUCCEEDED(back[1]) && after[0] && after[1],
           "before %08lX %08lX, now %08lX %08lX, back %08lX %08lX, after %d %d", was[0], was[1], now[0], now[1], back[0], back[1], after[0], after[1]);
    if (ok) {
        // The picture still on the pipeline.
        g.ctx->OMSetRenderTargets(1, &g.rtv, nullptr);
        g.rtv->Release(), g.window->Release();
        resizesafe::Did did, plain;
        int asked = 0;
        const HRESULT hr = resizesafe::Do(swap, [&] { ++asked; return change(1800, 900); }, did);
        const HRESULT again = resizesafe::Do(swap, [&] { return change(kWidth, kEye); }, plain);
        // ... and held by somebody for good: refused, asked for twice and no more.
        ID3D11Texture2D* kept = nullptr;
        swap->GetBuffer(0, IID_PPV_ARGS(&kept));
        resizesafe::Did last;
        int tries = 0;
        const HRESULT refused = resizesafe::Do(swap, [&] { ++tries; return change(1800, 900); }, last);
        if (kept)
            kept->Release();
        Report("o49b", "still on the pipeline: taken off it and done; held for good: refused, asked for twice",
               SUCCEEDED(hr) && SUCCEEDED(again) && plain == resizesafe::Did::kAtOnce && (asked == 1 ? did == resizesafe::Did::kAtOnce : asked == 2 && did == resizesafe::Did::kAgain) &&
                   refused == DXGI_ERROR_INVALID_CALL && tries == 2 && last == resizesafe::Did::kRefused,
               "%08lX in %d, %08lX; %08lX in %d", hr, asked, again, refused, tries);
        // Held by an overlay that has forgotten the game's picture chain: it lets go at a change once it has seen a Present again.
        ID3D11Texture2D* its = nullptr;
        swap->GetBuffer(0, IID_PPV_ARGS(&its));
        bool knows = false;
        int asks = 0, shown = 0;
        const auto overlaid = [&](UINT w, UINT h) {
            ++asks;
            if (knows && its)
                its->Release(), its = nullptr;
            return change(w, h);
        };
        resizesafe::Did third, never;
        const HRESULT let3 = resizesafe::Do(swap, [&] { return overlaid(1800, 900); }, [&] { ++shown; return knows = SUCCEEDED(swap->Present(0, DXGI_PRESENT_TEST)); }, third);
        const int asks3 = asks, shown3 = shown;
        const HRESULT home = change(kWidth, kEye);
        // ... and one that never does: refused, one Present made, asked for three times and no more.
        swap->GetBuffer(0, IID_PPV_ARGS(&kept));
        asks = shown = 0;
        const HRESULT stays = resizesafe::Do(swap, [&] { ++asks; return change(1800, 900); }, [&] { ++shown; return SUCCEEDED(swap->Present(0, DXGI_PRESENT_TEST)); }, never);
        if (kept)
            kept->Release();
        Report("o49c", "held by an overlay till it sees a Present: one is made, and then it's done; held whatever is done: refused, asked for three times",
               SUCCEEDED(let3) && third == resizesafe::Did::kAfterKnock && asks3 == 3 && shown3 == 1 && SUCCEEDED(home) && stays == DXGI_ERROR_INVALID_CALL && asks == 3 && shown == 1 &&
                   never == resizesafe::Did::kRefused,
               "%08lX in %d with %d made, %08lX; %08lX in %d with %d made", let3, asks3, shown3, home, stays, asks, shown);
        // A table of its own.
        static int s_ours = 0;
        static void* s_held = nullptr;
        struct Ours {
            static HRESULT STDMETHODCALLTYPE Present(IDXGISwapChain* c, UINT sync, UINT flags) {
                ++s_ours;
                return reinterpret_cast<HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT)>(s_held)(c, sync, flags);
            }
        };
        const auto table = [](IUnknown* o) { return *reinterpret_cast<void***>(o); };
        void** const shared = table(swap);
        void* const real = shared[8];
        void** const own = owntable::Make(shared, 8, reinterpret_cast<void*>(&Ours::Present), s_held);
        int wrong = !own, count = 0, first = 0;  // (count: which one is said, not only how many)
        const auto want = [&](bool good) {
            ++count;
            if (!good && !first)
                first = count;
            wrong += !good;
        };
        if (own) {
            owntable::Give(swap, own);
            want(s_held == real && own != shared && table(swap) == own && shared[8] == real);
            want(SUCCEEDED(swap->Present(0, 0)) && SUCCEEDED(swap->Present(0, DXGI_PRESENT_TEST)) && s_ours == 2);
            const HWND second = CreateWindowA(wc.lpszClassName, "", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
            DXGI_SWAP_CHAIN_DESC e = d;
            e.OutputWindow = second;
            IDXGISwapChain* other = nullptr;
            want(SUCCEEDED(factory->CreateSwapChain(g.device, &e, &other)) && other && table(other) == shared && shared[8] == real);
            want(other && SUCCEEDED(other->Present(0, 0)) && s_ours == 2);
            want(other && other->Release() == 0);
            DestroyWindow(second);
            want(SUCCEEDED(swap->Present(0, 0)) && s_ours == 3);
            DXGI_SWAP_CHAIN_DESC now2{};
            want(SUCCEEDED(change(1800, 900)) && SUCCEEDED(swap->GetDesc(&now2)) && now2.BufferDesc.Width == 1800 && now2.BufferDesc.Height == 900);
            ID3D11Texture2D* back2 = nullptr;
            want(SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(&back2))) && back2);
            if (back2)
                back2->Release();
            IDXGISwapChain1* one = nullptr;
            const DXGI_PRESENT_PARAMETERS whole{};
            want(SUCCEEDED(swap->QueryInterface(IID_PPV_ARGS(&one))) && one && table(one) == own && SUCCEEDED(one->Present1(0, 0, &whole)) && s_ours == 3);
            if (one)
                one->Release();
            IDXGIFactory* parent = nullptr;
            ID3D11Device* device = nullptr;
            want(SUCCEEDED(swap->GetParent(IID_PPV_ARGS(&parent))) && SUCCEEDED(swap->GetDevice(IID_PPV_ARGS(&device))) && device == g.device);
            if (parent)
                parent->Release();
            if (device)
                device->Release();
            want(SUCCEEDED(change(kWidth, kEye)) && SUCCEEDED(swap->Present(0, 0)) && s_ours == 4);
        }
        const bool ends = swap->Release() == 0;
        swap = nullptr;
        want(ends);
        Report("o49d", "the swap chain with a table of its own: ours called for it alone, another one made later has the real Present, and it's shown, resized, asked and ended as before", wrong == 0 && count == 12,
               "%d of %d wrong, the first the %d.; ours called %d times", wrong, count, first, s_ours);
    }
    g.window = window, g.rtv = rtv;
    if (swap)
        swap->Release();
    factory->Release(), adapter->Release(), dxgi->Release();
    DestroyWindow(hidden);
    Defaults();
}

int main(int argc, char** argv) {
    const double start = owntime::Micros();
    for (int i = 1; i < argc; ++i)
        g_frames = g_frames || std::strcmp(argv[i], "--frames") == 0;
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    const double refBefore = loadscale::Reference();  // (o10's limit against the PC's speed of the moment, at this idle priority, #52)
    test::g_fov = 2.0f * std::atan(500.0f / 1250.0f);
    Gpu g;
    if (!Setup(g)) {
        Skip("o*", "no software graphics card (WARP) here");
        std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
        return 0;
    }
    Shaders s{};
    s.picture = MakePs(g, 1, 0x4a68a7d8c656f62full);  // a tone map's
    s.hud = MakePs(g, 2, 0x3e75fa4c00000001ull);
    s.edgeR = MakePs(g, 3, 0x3e75fa4c00000002ull);
    s.edgeL = MakePs(g, 4, 0x3e75fa4c00000003ull);
    s.clear = MakePs(g, 5, 0x2b2ca40a51aa1b4dull);
    s.distance = MakePs(g, 6, 0x94a5f6c1e17c947dull);
    s.tint = MakePs(g, 7, 0x5553fe3fbb6528bbull);
    s.alone = MakePs(g, 8, 0x0bf13c2500000001ull);
    s.reader = MakePs(g, 9, 0x353d151100000001ull);
    s.hudReader = MakePs(g, 10, 0x2372326c00000001ull);
    overlay::NewFrame();

    // o0: the mod's own defaults, nothing set: each eye its own depth of field, the HUD at infinity (the same pixels in both eyes), the census on.
    RunFrame(g, s, Frame{});
    ReportAll(g, "o0", "the defaults as built: each eye its own depth of field (dofroute 1); the HUD at the same place in both eyes (huddepth 0); the rest as before",
              {{650, 700, kDistance0, "left depth of field: the first view's"}, {1650, 700, kDistance1, "right: the second's"}, {300, 500, kHud, "left HUD"},
               {245, 500, kLeftPicture, "left of the left HUD"}, {1300, 500, kHud, "right HUD"}, {1245, 500, kRightPicture, "left of the right HUD"},
               {450, 500, kTint1, "left tint"}, {1450, 500, kTint1, "right tint"}, {500, 50, kClear0, "left clear middle"}, {1500, 50, kClear1, "right clear middle"}});

    HudGpu h = MakeHudGpu(g);
    HudEyeDefault(g, h, s);

    // o1: as before 2026-11-25.
    Defaults();
    overlay::SetHudDepth(0.0f);
    overlay::SetDofRoute(false);
    RunFrame(g, s, Frame{});
    ReportAll(g, "o1", "as before (huddepth 0, dofroute 0): pictures in their halves; the first view's tint left out, the second's in both; the HUD alike in both; the clear middle each its own",
              {{100, 500, kLeftPicture, "left picture"}, {1100, 500, kRightPicture, "right picture"}, {450, 500, kTint1, "left tint (the second view's)"},
               {1450, 500, kTint1, "right tint"}, {300, 500, kHud, "left HUD"}, {1300, 500, kHud, "right HUD"}, {245, 500, kLeftPicture, "left of the left HUD"},
               {1245, 500, kRightPicture, "left of the right HUD"}, {500, 50, kClear0, "left clear middle (its own)"}, {1500, 50, kClear1, "right clear middle (its own)"},
               {975, 150, kEdgeRight, "right-edge piece, left"}, {1010, 150, kRightPicture, "nothing over the middle"}, {990, 850, kLeftPicture, "nothing over the middle"},
               {1025, 850, kEdgeLeft, "left-edge piece, right"}});
    // o2: the depth of field by distance with an eye's viewport.
    ReportAll(g, "o2a", "as before (dofroute 0): the depth of field by distance with an eye's viewport put the RIGHT eye's into the left eye (the case found)",
              {{650, 700, kDistance1, "left eye: the second view's"}, {1650, 700, kDistance1, "right eye"}});
    Defaults();
    overlay::SetHudDepth(0.0f);
    RunFrame(g, s, Frame{});
    ReportAll(g, "o2b", "dofroute 1: each eye its own depth of field (left the first view's, right the second's); the clear middle and the rest as before",
              {{650, 700, kDistance0, "left eye: the first view's"}, {1650, 700, kDistance1, "right eye: the second's"}, {500, 50, kClear0, "left clear middle"},
               {1500, 50, kClear1, "right clear middle"}, {450, 500, kTint1, "left tint"}, {1450, 500, kTint1, "right tint"}, {300, 500, kHud, "left HUD"},
               {1300, 500, kHud, "right HUD"}});
    {
        int said = 0;
        for (const std::string& l : test::g_log)
            said += l.find("the depth of field by distance (94a5f6c1e17c947d) drawn by the") != std::string::npos;
        Report("o2c", "each composite's first sight said once (its view and its viewport)", said >= 2, "%d lines", said);
    }
    // A composite only one view draws in a frame (never seen in the game; the review of 2e323f2): each eye still gets what the views drew. (The log from
    // here on: the census's line for these frames comes once a second, whenever that falls.)
    Defaults();
    overlay::SetHudDepth(0.0f);
    test::g_log.clear();
    Frame secondOnly;
    secondOnly.firstDistance = false;
    RunFrame(g, s, secondOnly);
    ReportAll(g, "o2d", "dofroute 1, the depth of field by distance (an eye's viewport) drawn by the second view alone: in both eyes as before 2026-11-25, not the right only",
              {{650, 700, kDistance1, "left eye: the second view's"}, {1650, 700, kDistance1, "right eye: the second view's"}});
    Frame firstOnly;
    firstOnly.secondDistance = false;
    RunFrame(g, s, firstOnly);
    ReportAll(g, "o2e", "drawn by the first view alone: the left eye its own, as the game draws it; the right eye none, its view drew none",
              {{650, 700, kDistance0, "left eye: the first view's"}, {1650, 700, kRightPicture, "right eye: its own picture"}});
    Frame clearSecondOnly;
    clearSecondOnly.firstClear = false;
    RunFrame(g, s, clearSecondOnly);
    ReportAll(g, "o2f", "the clear middle (the window's viewport) drawn by the second view alone: into the right half only, as before",
              {{500, 50, kLeftPicture, "left eye: its own picture"}, {1500, 50, kClear1, "right eye: the second view's"}});
    Sleep(1100);  // (the census's line for the frames above comes with the next at the latest)
    RunFrame(g, s, Frame{});
    {
        bool second = false, first = false;
        for (const std::string& l : test::g_log)
            if (l.find("screen effects in the last second") != std::string::npos) {
                second |= l.find("drawn by the second view alone") != std::string::npos && l.find("94a5f6c1e17c947d") != std::string::npos;
                first |= l.find("drawn by the first view alone") != std::string::npos;
            }
        Report("o2g", "the next frame with both views' composites each eye its own again; the census says the depth of field drawn by one view alone, either way",
               second && first && Is(g, 650, 700, kDistance0) && Is(g, 1650, 700, kDistance1) && Is(g, 500, 50, kClear0) && Is(g, 1500, 50, kClear1),
               "the second alone %s, the first alone %s; %s %s", second ? "said" : "NOT said", first ? "said" : "NOT said", At(g, 650, 700).c_str(),
               At(g, 1650, 700).c_str());
    }
    // o3: the HUD at a depth.
    Defaults();
    RunFrame(g, s, Frame{});
    ReportAll(g, "o3a", "huddepth 2 (40 px at 2 m here): the left eye's HUD 20 px right, the right eye's 20 px left",
              {{265, 500, kLeftPicture, "left of the left HUD"}, {275, 500, kHud, "left HUD's left edge"}, {365, 500, kHud, "left HUD's right edge"},
               {372, 500, kLeftPicture, "right of the left HUD"}, {1225, 500, kRightPicture, "left of the right HUD"}, {1235, 500, kHud, "right HUD's left edge"},
               {1325, 500, kHud, "right HUD's right edge"}, {1335, 500, kRightPicture, "right of the right HUD"}});
    ReportAll(g, "o3b", "nothing spilled across the middle: the right-edge piece's left copy stops at the left eye's edge, the left-edge piece's right copy starts at the right eye's",
              {{985, 150, kEdgeRight, "right-edge piece, left eye"}, {1005, 150, kRightPicture, "the right eye's first pixels"},
               {1975, 150, kEdgeRight, "right-edge piece, right eye"}, {1990, 150, kRightPicture, "past it"}, {10, 850, kLeftPicture, "the left eye's first pixels"},
               {30, 850, kEdgeLeft, "left-edge piece, left eye"}, {995, 850, kLeftPicture, "the left eye's last pixels"}, {1010, 850, kEdgeLeft, "left-edge piece, right eye"},
               {1040, 850, kRightPicture, "past it"}});
    ReportAll(g, "o3c", "the eye effects and the views' own passes not moved by the HUD's depth",
              {{405, 500, kTint1, "left tint's edge"}, {1405, 500, kTint1, "right tint's edge"}, {5, 50, kClear0, "left clear middle's edge"},
               {1005, 50, kClear1, "right clear middle's edge"}, {605, 700, kDistance0, "left depth of field's edge"}, {1605, 700, kDistance1, "right's"}});
    {
        int said = 0;
        for (const std::string& l : test::g_log)
            said += l.find("the HUD at 2.00 m: each eye's copy moved 20 px") != std::string::npos;
        Report("o3d", "the HUD's place said", said >= 1, "%d lines", said);
    }
    g_probe = true;
    g_scissorsSeen.clear();
    RunFrame(g, s, Frame{});
    g_probe = false;
    {
        bool inside = !g_scissorsSeen.empty();
        std::string outside = "none outside";
        for (const D3D11_RECT& r : g_scissorsSeen)
            if (r.left < 0 || r.top < 0 || r.right > static_cast<LONG>(kWidth) || r.bottom > static_cast<LONG>(kEye)) {
                inside = false;
                char t[96];
                std::snprintf(t, sizeof(t), "one at %ld %ld %ld %ld", r.left, r.top, r.right, r.bottom);
                outside = t;
                break;
            }
        Report("o3e", "each placed HUD draw's scissor rectangle within the window, rows 0..1000 (never +-2^20: past D3D11's +-32768, which a driver needn't clamp)",
               inside, "%zu rectangles; %s", g_scissorsSeen.size(), outside.c_str());
    }
    // o4: scaled (the tint left out: the scaled HUD comes over its place).
    Defaults();
    overlay::SetHudDepth(0.0f);
    overlay::SetHudScale(0.5f);
    Frame noTint;
    noTint.tint = false;
    RunFrame(g, s, noTint);
    ReportAll(g, "o4a", "hudscale 0.5: the HUD half its size about each eye's middle (250..350 -> 375..425, rows 400..600 -> 450..550)",
              {{370, 500, kLeftPicture, "left of it"}, {380, 500, kHud, "its left"}, {420, 500, kHud, "its right"}, {430, 500, kLeftPicture, "right of it"},
               {400, 445, kLeftPicture, "above it"}, {400, 455, kHud, "its top"}, {1380, 500, kHud, "right eye's"}, {1430, 500, kRightPicture, "right of the right eye's"}});
    overlay::SetHudDepth(2.0f);
    RunFrame(g, s, noTint);
    ReportAll(g, "o4b", "hudscale 0.5 at 2 m: scaled, then moved by each eye's share",
              {{390, 500, kLeftPicture, "left of it"}, {400, 500, kHud, "its left (395)"}, {440, 500, kHud, "its right (445)"}, {450, 500, kLeftPicture, "right of it"},
               {1360, 500, kHud, "right eye's left (1355)"}, {1400, 500, kHud, "right eye's right (1405)"}, {1410, 500, kRightPicture, "right of it"}});
    // o4c-e: in a vehicle, the head turned (#152): the HUD where the vehicle points.
    Defaults();
    overlay::SetHudDepth(0.0f);
    togetherpolicy::SetMode(togetherpolicy::Mode::kTogether);
    test::g_ahead = 1, test::g_aheadX = 0.2f, test::g_aheadY = -0.1f;
    RunFrame(g, s, noTint);
    ReportAll(g, "o4c", "the vehicle's ahead 0.2 right and 0.1 down: the HUD 250 px right and 125 down in both eyes, a little larger (489..593, rows 522..728)",
              {{480, 650, kLeftPicture, "left of it"}, {495, 650, kHud, "its left"}, {588, 650, kHud, "its right"}, {600, 600, kLeftPicture, "right of it"},
               {540, 515, kLeftPicture, "above it"}, {540, 530, kHud, "its top"}, {540, 722, kHud, "its foot"}, {540, 735, kLeftPicture, "below it"},
               {1480, 650, kRightPicture, "left of the right eye's"}, {1495, 650, kHud, "the right eye's left"}, {1588, 650, kHud, "the right eye's right"}});
    test::g_ahead = 2;
    RunFrame(g, s, noTint);
    ReportAll(g, "o4d", "too far aside to be seen: no HUD in either eye",
              {{300, 500, kLeftPicture, "its place on the face"}, {540, 650, kLeftPicture, "where it last was"}, {1300, 500, kRightPicture, "the right eye's"}});
    overlay::SetHudSeat(false);
    RunFrame(g, s, noTint);
    ReportAll(g, "o4e", "hudseat 0: on the face as before", {{300, 500, kHud, "left eye's"}, {1300, 500, kHud, "right eye's"}, {540, 650, kLeftPicture, "beside it"}});
    overlay::SetHudSeat(true);
    togetherpolicy::SetMode(togetherpolicy::Mode::kCampaign);
    test::g_ahead = 0;
    // o5: a HUD piece reading an eye's picture.
    Defaults();
    Frame withReader;
    withReader.hudReader = true;
    RunFrame(g, s, withReader);
    ReportAll(g, "o5", "a HUD piece reading an eye's picture: drawn at the left and into the right half, each moved by its share",
              {{615, 900, kLeftPicture, "left of the left one"}, {625, 900, kHudReader, "left one (620..720)"}, {715, 900, kHudReader, "its right"},
               {725, 900, kLeftPicture, "past it"}, {1575, 900, kRightPicture, "left of the right one"}, {1585, 900, kHudReader, "right one (1580..1680)"},
               {1675, 900, kHudReader, "its right"}, {1685, 900, kRightPicture, "past it"}});
    // o6: the census (said at most once a second: each frame here after a second's wait).
    Defaults();
    test::g_log.clear();
    Frame aloneFrame;
    aloneFrame.alone = true;
    Sleep(1100);
    RunFrame(g, s, aloneFrame);
    {
        bool said = false;
        for (const std::string& l : test::g_log)
            said |= l.find("screen effects in the last second") != std::string::npos && l.find("no match") != std::string::npos &&
                    l.find("0bf13c2500000001") != std::string::npos;
        Report("o6a", "an effect the first view drew alone: left out as before (nowhere), and said by its checksum",
               said && Is(g, 850, 350, kLeftPicture) && Is(g, 1850, 350, kRightPicture), "%s; %s; %s", said ? "said" : "NOT said", At(g, 850, 350).c_str(),
               At(g, 1850, 350).c_str());
    }
    test::g_log.clear();
    Sleep(1100);  // (a second's line)
    RunFrame(g, s, Frame{});
    {
        bool said = false;
        for (const std::string& l : test::g_log)
            said |= l.find("screen effects in the last second") != std::string::npos;
        Report("o6b", "a frame with every effect matched: nothing new said", !said, "%s", said ? "a line" : "no line");
    }
    // o7: fxreaders.
    Defaults();
    Frame readerFrame;
    readerFrame.reader = true;
    RunFrame(g, s, readerFrame);
    ReportAll(g, "o7a", "fxreaders 0: an eye effect reading its view's picture as before: the second view's in both eyes",
              {{150, 300, kReader1, "left eye: the second view's"}, {1150, 300, kReader1, "right eye"}});
    overlay::SetReaders(true);
    RunFrame(g, s, readerFrame);
    ReportAll(g, "o7b", "fxreaders 1: each eye its own view's (the first view's between the pictures, the second's into the right half only)",
              {{150, 300, kReader0, "left eye: the first view's"}, {1150, 300, kReader1, "right eye: the second's"}});
    // o8: fxhold.
    Defaults();
    overlay::SetHold(true);
    std::string seen;
    for (int frame = 1; frame <= 3; ++frame) {
        RunFrame(g, s, aloneFrame);
        seen += Is(g, 850, 350, kAlone0) ? "L" : "-";
        seen += Is(g, 1850, 350, kAlone0) ? "R " : "- ";
    }
    RunFrame(g, s, aloneFrame);
    const bool held = Is(g, 850, 350, kAlone0) && Is(g, 1850, 350, kAlone0) && Is(g, 795, 350, kLeftPicture) && Is(g, 1795, 350, kRightPicture) &&
                      Is(g, 905, 350, kLeftPicture) && Is(g, 1905, 350, kRightPicture);
    Report("o8a", "fxhold 1: left out three frames (the census's streak), then in both eyes at its own place, its constants as at its draw (the one buffer filled again since)",
           seen == "-- -- -- " && held, "frames 1-3: %s; frame 4: %s %s", seen.c_str(), At(g, 850, 350).c_str(), At(g, 1850, 350).c_str());
    Frame twinFrame = aloneFrame;
    twinFrame.aloneTwin = true;
    Sleep(1100);  // (the census's line with the held one comes with this frame)
    RunFrame(g, s, twinFrame);
    const bool twinSkipped = Is(g, 850, 350, kAlone0) && Is(g, 1850, 350, kAlone0);
    const std::string twinSeen = At(g, 850, 350) + " " + At(g, 1850, 350);
    RunFrame(g, s, twinFrame);
    const bool matchedAgain = Is(g, 850, 350, kAlone1) && Is(g, 1850, 350, kAlone1);
    Report("o8b", "its twin from the second view: that frame the held one serves both eyes; the next, matched as any eye effect (the hold ended)",
           twinSkipped && matchedAgain, "the twin's frame %s; the next %s %s", twinSeen.c_str(), At(g, 850, 350).c_str(), At(g, 1850, 350).c_str());
    {
        bool said = false;
        for (const std::string& l : test::g_log)
            said |= l.find("held for the right eye (fxhold)") != std::string::npos;
        Report("o8c", "the held effect said by the census", said, "%s", said ? "said" : "not said");
    }
    CoverRows(g, s);
    ResizeRows(g, s);
    // o9: nothing taken with one view, or in the scope's picture.
    Defaults();
    test::g_rightAtLeft = false;
    int took = -1;
    RunFrame(g, s, Frame{}, &took);
    const int oneView = took;
    test::g_rightAtLeft = true;
    scopeview::g_drawing = true;
    RunFrame(g, s, Frame{}, &took);
    const int scope = took;
    Defaults();
    Report("o9", "nothing taken with one view or while the scope's own picture is drawn", oneView == 0 && scope == 0, "taken: %d with one view, %d in the scope's",
           oneView, scope);
    HitMarkRows(g, s);
    HudEyeRows(g, s, h);
    {
        // o47: the bag's dark (scenebag.h): each eye's half laid once a picture, over all of that eye's own passes and under the HUD. In the game on 2026-12-23 it was laid as the right eye's picture had come,
        // and the second view's depth of field, drawn after it, put the blurred room back round the bag in the right eye alone.
        struct Laid {
            int halves;
            bool left, right, hud;  // the first view's own pass is there, the second's, the HUD
        };
        std::vector<Laid> laid;
        scenebagrun::g_laid = [&](int halves) {
            ReadBack(g);
            laid.push_back({halves, Is(g, 650, 700, kDistance0), Is(g, 1650, 700, kDistance1), Is(g, 300, 500, kHud) || Is(g, 1300, 500, kHud)});
        };
        std::string said;
        const auto run = [&](const char* what, const Frame& f) {
            Defaults();
            overlay::SetHudDepth(0.0f);
            laid.clear();
            scenebagrun::g_missed = 0;
            RunFrame(g, s, f);
            said += std::string(what) + ":";
            for (const Laid& l : laid)
                said += " " + std::to_string(l.halves) + (l.left ? "L" : "") + (l.right ? "R" : "") + (l.hud ? "H" : "");
            said += scenebagrun::g_missed ? " missed; " : "; ";
        };
        run("both views' own", Frame{});
        const bool own = laid.size() == 2 && laid[0].halves == 1 && laid[0].left && !laid[0].right && laid[1].halves == 2 && laid[1].right && !laid[0].hud && !laid[1].hud && !scenebagrun::g_missed;
        Frame f;
        f.hud = f.edges = false;
        run("no HUD", f);
        const bool bare = laid.size() == 2 && laid[1].halves == 2 && laid[1].right && !scenebagrun::g_missed;
        f = Frame{};
        f.clear = f.distance = false;
        run("none of their own", f);
        const bool none = laid.size() == 1 && laid[0].halves == 3 && !laid[0].hud && !scenebagrun::g_missed;
        f = Frame{};
        f.secondClear = f.secondDistance = false;
        run("the first view's alone", f);
        const bool first = laid.size() == 2 && laid[1].halves == 2 && !laid[1].hud && !scenebagrun::g_missed;
        f.hud = f.edges = false;
        run("the first view's alone, no HUD", f);
        const bool lost = laid.size() == 1 && laid[0].halves == 1 && scenebagrun::g_missed == 1;
        scenebagrun::g_laid = nullptr;
        Defaults();
        Report("o47", "the bag's dark over each eye's own passes and under the HUD, each half once a picture; a right half never laid is counted", own && bare && none && first && lost, "%s", said.c_str());
    }
    const double ms = (owntime::Micros() - start) / 1000.0;  // (the thread's own, 2.7 s: by the clock it took 12 s alone, and 521 on a full PC)
    Report("o10", "the time", ms < 30000.0, "%.0f ms", ms);
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
