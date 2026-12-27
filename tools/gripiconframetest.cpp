// The grip icon in whole frames, as the mod makes them: src/gripicon_run.cpp, src/gripicondraw.cpp and src/overlay.cpp themselves behind a hooked
// ID3D11DeviceContext::Draw (as effects.cpp hooks it) on Windows' software device, the game's side made up here: a use point in memory, the eyes' cameras, a
// 2000 x 1000 window with each eye's picture and a piece of the HUD. Every draw of the mod's own goes through that hook too, and the icon was lost to it twice
// (the count of the eyes' pictures; the left eye's icon copied into the right eye): neither shows with the drawing run by itself (gripicontest).
//   n1  a door's prompt: one icon in each eye, at its own place there, and the game's prompt not drawn: with the HUD up or not, the orange markers taken off
//       or left, the HUD at a depth and smaller; two eyes' pictures counted at the end of every frame; never two prompts and never none, frame by frame
//   n2  a gun on the ground: no sign at all; "gunsign 1": one in each eye
//   n3  a quick-time event with the HUD coming and going under it: the icon in both eyes in every frame from its first to its end, the game's clip told "Reset"
//   n4  SPACE with nothing of the grips' awaited (play's own Jump): the game's clip stays, no icon
//   n5  a level left with an event up (a load, no soldier): the icon goes with it, and a door's shows again after
//   n6  the player's hands and gun over it, by each eye's own depth
//   n7  the pause menu, a place that can't be read, one flat view: the game's own prompt stays, and the log says why, once each
//   n8  "gripicon 0": nothing taken, not a pixel changed
// Usage: gripiconframetest       (the exit code is the number of failed checks)

#define THE_REAL_GRIPICON
#define main overlaytest_main
#include "overlaytest.cpp"
#undef main

#include <MinHook.h>

#include "../src/camera.h"
#include "../src/gamebuild.h"
#include "../src/gripicon.h"
#include "../src/gripicon_run.h"
#include "../src/gripicondraw.h"
#include "../src/input.h"
#include "../src/skin.h"

// ---- The rest of the game's side ----
namespace test {
bool g_paused = false, g_qteLive = false, g_scene = false;
views::BuiltCameras g_eyes;
}  // namespace test
#if __has_include("../src/hudplacerun.h")  // (overlaytest.cpp has the cameras' stand-in then)
void SetCameras() { test::g_cameras = test::g_eyes, test::g_haveCameras = true; }
#else
namespace views {
bool LastCameras(BuiltCameras& out) {
    out = test::g_eyes;
    return true;
}
}  // namespace views
void SetCameras() {}
#endif
namespace views {
bool EyeSize(int& w, int& h) {
    w = h = kEye;
    return true;
}
}  // namespace views
namespace camera {
bool SafeRead(uintptr_t, void*, size_t) { return false; }  // (the game's table of words: not here, the icon stands without them)
}
namespace skin {
bool GamePaused() { return test::g_paused; }
}
namespace input {
bool QteAnyLive() { return test::g_qteLive; }
bool InCutscene() { return test::g_scene; }
}  // namespace input
#if __has_include("../src/tutorial_run.h")  // (the tips: none here)
#include "../src/tutorial_run.h"
namespace tutorialrun {
std::atomic<bool> g_up{false};
bool SignOverGun() { return false; }
bool KeepsSign(const char*) { return false; }
bool Also(bool ring) { return ring; }
void EyePicture(ID3D11DeviceContext*, int, const gripicon::Camera&, ID3D11Texture2D*, float, float) {}
}  // namespace tutorialrun
#endif
#if __has_include("../src/cardrun.h")  // (the cards of the player's controller: none here)
#include "../src/cardrun.h"
namespace cardrun {
std::atomic<bool> g_up{false};
void EyePicture(int, const gripicon::Camera&) {}
}  // namespace cardrun
#endif

namespace {

using DrawFn = void(STDMETHODCALLTYPE*)(ID3D11DeviceContext*, UINT, UINT);
DrawFn g_draw = nullptr;
void STDMETHODCALLTYPE DrawHook(ID3D11DeviceContext* c, UINT count, UINT start) {  // (effects.cpp's Draw0, its end)
    if (!overlay::Draw(c, count, [&] { g_draw(c, count, start); }))
        g_draw(c, count, start);
}

// The window's chain, of which the Present asks its device and its picture.
struct Chain final : IDXGISwapChain {
    ID3D11Device* device = nullptr;
    ID3D11Texture2D* window = nullptr;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, UINT, const void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID, const IUnknown*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, UINT*, void*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetParent(REFIID, void**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID id, void** out) override { return device->QueryInterface(id, out); }
    HRESULT STDMETHODCALLTYPE Present(UINT, UINT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetBuffer(UINT, REFIID id, void** out) override { return window->QueryInterface(id, out); }
    HRESULT STDMETHODCALLTYPE SetFullscreenState(BOOL, IDXGIOutput*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetFullscreenState(BOOL*, IDXGIOutput**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetDesc(DXGI_SWAP_CHAIN_DESC*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ResizeBuffers(UINT, UINT, UINT, DXGI_FORMAT, UINT) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ResizeTarget(const DXGI_MODE_DESC*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetContainingOutput(IDXGIOutput**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetFrameStatistics(DXGI_FRAME_STATISTICS*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetLastPresentCount(UINT*) override { return E_NOTIMPL; }
};

// A use point as gripicon_run.cpp reads one: its data, what carries it (four rows, its place the last), the game's own layer.
struct Point {
    uint32_t entity[16] = {}, self[4] = {};
    float carried[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    uint8_t data[0x100] = {}, layer[0x100] = {};
    uint32_t offset[3] = {};
    Point(float x, float y, float z) {
        carried[12] = x, carried[13] = y, carried[14] = z;
        entity[gripprompts::kDataAt / 4] = Word(data), entity[0x1C / 4] = Word(carried), self[1] = Word(layer);
    }
    static uint32_t Word(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }
};
uint32_t Answered() {
    gripprompts::Answers a;
    a.on = a.quickTime = a.use = a.guns = a.tap = true;
    return gripprompts::Pack(a);
}
bool Tagged(const Point& p, uint32_t icon, int action, bool hold) {
    gripprompts::Tag t;
    t.icon = icon, t.action = action, t.radius = 2.0f, t.hold = hold;
    static char s_none[4] = {};
    return gripicon::TakeTag(t, Answered(), p.self, Point::Word(p.entity), 7, Point::Word(s_none), Point::Word(s_none), 0, Point::Word(p.offset), hold);
}
bool Door(const Point& p) { return Tagged(p, gripprompts::kIconUse, gripprompts::kActionInteract, false); }
bool Gun(const Point& p) { return Tagged(p, gripprompts::kIconGun, -1, true); }

struct Rig {
    Gpu g;
    Shaders s{};
    Chain chain;
    ID3D11DepthStencilView* depth = nullptr;
    float cleared = 1.0f;  // the eyes' depth: far
    int counted = 0;       // the eyes' pictures as the Present ends
    std::vector<uint8_t> plain[2];  // the frame with no icon, with the HUD and without
};
struct Shape {
    bool eyes = true, hud = true;
};
void GameQuad(Rig& r, ID3D11PixelShader* ps, bool window, float x0, float x1, float y0, float y1, const Color& c, bool blended) {
    ID3D11DeviceContext* ctx = r.g.ctx;
    const D3D11_VIEWPORT v{0.0f, 0.0f, window ? float(kWidth) : float(kEye), float(kEye), 0.0f, 1.0f};
    ctx->RSSetViewports(1, &v);
    ctx->RSSetState(nullptr);
    ctx->OMSetBlendState(blended ? r.g.blended : nullptr, nullptr, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(nullptr, 0);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(ctx->Map(r.g.constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        const float data[8] = {x0, y0, x1, y1, c.r, c.g, c.b, 1.0f};
        std::memcpy(m.pData, data, sizeof(data));
        ctx->Unmap(r.g.constants, 0);
    }
    ctx->VSSetShader(r.g.vs, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &r.g.constants);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &r.g.constants);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->OMSetRenderTargets(1, &r.g.rtv, nullptr);
    ctx->Draw(6, 0);
}
void Make(Rig& r, const Shape& f = {}) {
    const float black[4] = {0, 0, 0, 1};
    r.g.ctx->ClearRenderTargetView(r.g.rtv, black);
    test::g_eyes.build++;
    SetCameras();
    if (f.eyes)
        for (int eye = 0; eye < 2; ++eye) {
            r.g.ctx->ClearDepthStencilView(r.depth, D3D11_CLEAR_DEPTH, r.cleared, 0);
            if (gripicon::Watching())  // (depth3d.cpp's hook)
                gripicon::NoteClear(r.depth, D3D11_CLEAR_DEPTH);
            GameQuad(r, r.s.picture, true, -1.0f, 0.0f, -1.0f, 1.0f, kLeftPicture, false);  // (one colour in both, so that an icon is as many pixels in each)
        }
    if (f.hud)
        GameQuad(r, r.s.hud, false, Nx(20), Nx(80), Ny(980), Ny(940), kEdgeRight, true);
    overlay::FinishFrame(&r.chain);
    gripicon::Present(&r.chain);
    r.counted = overlay::EyePicturesSoFar();
    overlay::NewFrame();
    ReadBack(r.g);
}

// Where the frame differs from the plain one, an eye at a time.
struct Seen {
    int pixels = 0, x0 = 100000, x1 = -1, y0 = 100000, y1 = -1;
    float X() const { return 0.5f * (x0 + x1 + 1); }
    int Wide() const { return x1 - x0 + 1; }
};
Seen Look(const Rig& r, bool hud, int eye) {
    Seen s;
    const std::vector<uint8_t>& plain = r.plain[hud];
    for (int y = 0; y < static_cast<int>(kEye); ++y)
        for (int x = 0; x < static_cast<int>(kEye); ++x) {
            const size_t at = (static_cast<size_t>(y) * kWidth + eye * kEye + x) * 4;
            const int off = std::abs(r.g.pixels[at] - plain[at]) + std::abs(r.g.pixels[at + 1] - plain[at + 1]) + std::abs(r.g.pixels[at + 2] - plain[at + 2]);
            if (off > 60)
                ++s.pixels, s.x0 = (std::min)(s.x0, x), s.x1 = (std::max)(s.x1, x), s.y0 = (std::min)(s.y0, y), s.y1 = (std::max)(s.y1, y);
        }
    return s;
}
// One icon in each eye, `metres` before the middle of the eyes: each at its own eye's place, as big as the other's.
bool OneInEach(const Rig& r, bool hud, float metres, std::string& said) {
    const Seen l = Look(r, hud, 0), q = Look(r, hud, 1);
    const float across = kEye / (2.0f * std::tan(0.5f * test::g_eyes.eyeFov)) * 0.032f / metres;
    const bool ok = l.pixels > 2000 && std::abs(l.pixels - q.pixels) < l.pixels / 50 && std::abs(l.Wide() - q.Wide()) <= 3 && std::fabs(l.X() - (500.0f + across)) < 4.0f &&
                    std::fabs(q.X() - (500.0f - across)) < 4.0f;
    char line[200];
    std::snprintf(line, sizeof(line), "left %d px at %.0f, %d wide; right %d px at %.0f, %d wide (wanted at %.0f and %.0f)", l.pixels, l.X(), l.Wide(), q.pixels, q.X(), q.Wide(), 500.0f + across,
                  500.0f - across);
    said = line;
    return ok;
}
bool None(const Rig& r, bool hud) { return Look(r, hud, 0).pixels == 0 && Look(r, hud, 1).pixels == 0; }
int Said(const char* what) {
    int n = 0;
    for (const std::string& l : test::g_log)
        n += l.find(what) != std::string::npos;
    return n;
}
void Words(const char* text) {
    char copy[200];
    strcpy_s(copy, text);
    gripicon::ReadText(copy);
}
double Clock() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}
// Frames for this long, and this many at least (another program may have the processor).
struct For {
    double end;
    int left;
    explicit For(double s, int frames = 6) : end(Clock() + s), left(frames) {}
    explicit operator bool() { return --left >= 0 || Clock() < end; }
};
// What was up goes: frames with nothing asked for.
void Clear(Rig& r) {
    for (For more(0.6); more;)
        Make(r);
}

void Run(Rig& r) {
    const Point door(0.0f, 1.7f, -1.6f), gun(0.0f, 1.2f, -1.5f);
    std::string said, first;
    for (bool hud : {false, true}) {
        Make(r, {true, hud});
        r.plain[hud] = r.g.pixels;
    }

    // ---- n1 ----
    const struct {
        const char* what;
        bool orange;
        float depth, scale;
    } ways[] = {{"as it comes", false, 0.0f, 1.0f}, {"orangemarkers 1", true, 0.0f, 1.0f}, {"huddepth 2, hudscale 0.8", false, 2.0f, 0.8f}, {"the same, orangemarkers 1", true, 2.0f, 0.8f}};
    int wrong = 0, frames = 0;
    for (const auto& way : ways)
        for (bool hud : {true, false}) {
            overlay::SetKeepOrange(way.orange);
            overlay::SetHudDepth(way.depth);
            overlay::SetHudScale(way.scale);
            Clear(r);
            Make(r, {true, hud});
            r.plain[hud] = r.g.pixels;  // (the HUD's own piece where these words put it)
            int own = 0;
            for (For more(0.6); more; ++frames) {
                own += !Door(door);  // (the game draws its own prompt then)
                Make(r, {true, hud});
                wrong += r.counted != 2 || overlay::LastFramePictures() != 2;
            }
            const bool one = OneInEach(r, hud, 1.6f, said);
            if (!one || own)
                std::printf("    %s, %s: %d frames of the game's own prompt beside it; %s\n", way.what, hud ? "with the HUD" : "no HUD", own, said.c_str()), ++wrong;
            if (first.empty())
                first = said;
        }
    overlay::SetKeepOrange(false);
    overlay::SetHudDepth(0.0f);
    overlay::SetHudScale(1.0f);
    Clear(r);
    for (bool hud : {false, true}) {
        Make(r, {true, hud});
        r.plain[hud] = r.g.pixels;
    }
    Report("n1", "a door's prompt: one icon in each eye at its own place, the game's not drawn, HUD or none, the orange markers off or on, the HUD placed", wrong == 0, "%d wrong in %d frames; %s", wrong,
           frames, first.c_str());

    // ---- n2 ----
    wrong = 0;
    for (For more(0.5); more;) {
        wrong += !Gun(gun);
        Make(r);
        wrong += !None(r, true);
    }
    Words("gunsign 1\n");
    for (For more(0.6); more;) {
        wrong += !Gun(gun);
        Make(r);
    }
    const Seen left = Look(r, true, 0), right = Look(r, true, 1);
    wrong += left.pixels < 2000 || std::abs(left.pixels - right.pixels) > left.pixels / 50;
    Words("");
    Clear(r);
    Report("n2", "a gun on the ground: no sign, the game's neither; \"gunsign 1\" one in each eye", wrong == 0, "%d wrong; with the word %d and %d px", wrong, left.pixels, right.pixels);

    // ---- n3 ----
    wrong = 0, frames = 0;
    test::g_qteLive = true;
    bool reset = gripicon::TakeEvent("EIAQuicktimeDown;start", Answered());
    for (For more(0.5, 14); more; ++frames) {
        const bool hud = frames / 3 % 2 != 0;
        Make(r, {true, hud});
        if (!OneInEach(r, hud, gripicon::kAhead, said)) {
            if (!wrong++)
                std::printf("    frame %d, %s: %s\n", frames, hud ? "with the HUD" : "no HUD", said.c_str());
        }
    }
    reset = reset && gripicon::TakeEvent("EIAQuicktimeDown;success", Answered());
    Make(r);
    wrong += Look(r, true, 0).pixels < 2000 || !reset;
    Clear(r);
    wrong += !None(r, true);
    Report("n3", "a quick-time event in every frame from its first, the HUD coming and going", wrong == 0, "%d wrong in %d frames; %s; its clip told Reset %s, gone after its end", wrong, frames, said.c_str(),
           reset ? "each time" : "NOT");

    // ---- n4 ----
    test::g_qteLive = false;
    const bool jump = gripicon::TakeEvent("EIAQuicktimeDown;start", Answered());
    Make(r);
    const bool quiet = None(r, true);
    test::g_scene = true;
    const bool scene = gripicon::TakeEvent("EIAQuicktimeDown;start", Answered());
    test::g_scene = false;
    gripicon::TakeEvent("Reset", Answered());
    const bool key = gripicon::TakeEvent("EIAQuicktimeRight;start", Answered());
    Make(r);
    Report("n4", "SPACE with nothing of the grips' awaited is the game's own; in a scene, and any other key, the icon's", !jump && quiet && scene && key && OneInEach(r, true, gripicon::kAhead, said),
           "taken: %s; no icon %s; in a scene %s, E %s", jump ? "YES" : "no", quiet ? "yes" : "NO", scene ? "yes" : "NO", key ? "yes" : "NO");

    // ---- n5 ----
    test::g_soldier = false;
    for (For more(0.7); more;)
        Make(r, {false, false});  // (a loading screen: no eye's picture)
    test::g_soldier = true;
    Make(r), Make(r);
    const bool gone = None(r, true);
    int own = 0;
    for (For more(0.6); more;) {
        own += !Door(door);
        Make(r);
    }
    const bool back = OneInEach(r, true, 1.6f, said);
    Report("n5", "a level left with an event up: its icon gone with it, a door's shows again", gone && back && own <= 1, "gone %s; %d frames of the game's own; %s", gone ? "yes" : "NO", own, said.c_str());

    // ---- n6 ----
    r.cleared = 0.0f;  // (everything at the near plane: a hand before the whole of each eye)
    int hands = 0;
    for (int i = 0; i < 3; ++i)
        Door(door), Make(r);
    hands += Look(r, true, 0).pixels + Look(r, true, 1).pixels;
    r.cleared = 1.0f;
    Door(door), Make(r);
    const bool shown = OneInEach(r, true, 1.6f, said);
    Report("n6", "the player's hands over it, by each eye's own depth", hands == 0 && shown && Said("the player's hands and gun kept over it") >= 1, "%d px over the hands; clear of them %s", hands, said.c_str());

    // ---- n7 ----
    test::g_paused = true;
    Make(r);
    const bool paused = Door(door);
    Make(r);
    const bool menu = None(r, true);
    test::g_paused = false;
    Make(r);
    Point lost(0.0f, 1.7f, -1.6f);
    lost.entity[0x1C / 4] = 0;
    const bool unread = Door(lost) || Door(lost);
    Make(r, {false, true});
    const bool flat = Door(door), flatAgain = Door(door);
    const int why = Said("stays the game's own: the game is paused"), place = Said("stays the game's own: its place can't be read"), two = Said("stays the game's own: the last picture wasn't both eyes' own");
    Report("n7", "the pause menu, a place that can't be read, one flat view: the game's own stays, said once each", !paused && menu && !unread && !flat && !flatAgain && why == 1 && place == 1 && two == 1,
           "taken: paused %d, unread %d, flat %d; said %d, %d and %d times", paused, unread, flat || flatAgain, why, place, two);

    // ---- n8 ----
    Make(r);
    Words("gripicon 0\n");
    Clear(r);
    Make(r);
    int taken = 0;
    for (int i = 0; i < 5; ++i) {
        taken += Door(door) + Gun(gun) + gripicon::TakeEvent("EIAQuicktimeRight;start", Answered());
        Make(r);
    }
    const bool same = r.g.pixels == r.plain[true];
    Report("n8", "gripicon 0: nothing taken, not a pixel changed", taken == 0 && same, "%d taken; the picture %s", taken, same ? "as without the mod's icon" : "CHANGED");
}

}  // namespace

int main() {
    Rig r;
    const char* why = nullptr;
    void* draw = nullptr;
    if (!Setup(r.g)) {
        Skip("n0", "no software graphics card (WARP) here");
        std::printf("gripiconframetest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
        return 0;
    }
    draw = (*reinterpret_cast<void***>(r.g.ctx))[13];
    const bool hooked = MH_Initialize() == MH_OK && MH_CreateHook(draw, reinterpret_cast<void*>(&DrawHook), reinterpret_cast<void**>(&g_draw)) == MH_OK && MH_EnableHook(draw) == MH_OK;
    r.chain.device = r.g.device, r.chain.window = r.g.window;
    r.s.picture = MakePs(r.g, 1, 1), r.s.hud = MakePs(r.g, 2, 2);
    D3D11_TEXTURE2D_DESC d{};
    d.Width = d.Height = kEye, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R24G8_TYPELESS, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* depth = nullptr;
    D3D11_DEPTH_STENCIL_VIEW_DESC v{};
    v.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D, v.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    const bool made = SUCCEEDED(r.g.device->CreateTexture2D(&d, nullptr, &depth)) && SUCCEEDED(r.g.device->CreateDepthStencilView(depth, &v, &r.depth));
    test::g_fov = 2.0f * std::atan(0.5f * kEye / 1250.0f);
    views::BuiltCameras& c = test::g_eyes;
    const float rows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};  // (level, looking along -z)
    std::memcpy(c.headRows, rows, sizeof(rows)), std::memcpy(c.gameRows, rows, sizeof(rows));
    c.headEye[1] = c.gameEye[1] = 1.7f;
    c.eyeFov = c.gameFov = test::g_fov, c.eyeAspect = c.gameAspect = 1.0f, c.nearPlane = 0.06f, c.farPlane = 5000.0f;
    Words("");
    for (const double end = Clock() + 60.0; Clock() < end && !gripicondraw::Ready(r.g.device, &why) && !why;)
        Sleep(10);
    if (!hooked || !made || !r.s.picture || !r.s.hud || !gripicondraw::Ready(r.g.device, &why)) {
        Report("n0", "the frame's makings", false, "the hook %d, the depth %d; %s", hooked, made, why ? why : "the icon's picture not made in a minute");
    } else {
        Run(r);
    }
    std::printf("gripiconframetest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
