// src/vrmenu.cpp itself, a frame at a time as xr_runtime.cpp, input.cpp and overlay.cpp call it: the game, the headset's runtime and Windows' pointer are
// played here, the pictures made on Windows' own software device. What tools/vrmenutest.cpp can't see: the headset put on after the menu came up, a session
// gone with one up, the words of weapon.txt with choices kept, a mask drawn before anything else, RECENTER's three seconds, what a frame of play costs.
// (vrmenu.cpp is taken in whole, so that the test reaches its own state; the files it keeps are the test's, in the temporary folder.)

#include "../src/vrmenu.cpp"

#include <cstdarg>

namespace {
int g_checks = 0, g_bad = 0;
#define CHECK(ok, ...)                            \
    do {                                          \
        ++g_checks;                               \
        if (!(ok)) {                              \
            ++g_bad;                              \
            std::printf("FAILED: " __VA_ARGS__);  \
            std::printf("\n");                    \
        }                                         \
    } while (0)

// ---- The game, the runtime and Windows ----
std::vector<std::string> g_log;
int Said(const char* what) {
    int n = 0;
    for (const std::string& l : g_log)
        n += l.find(what) != std::string::npos;
    return n;
}
float g_vibrates = -1.0f;
int g_gunHand = -1;
int g_partWide = -1;
float g_pointX = -1.0f, g_pointY = -1.0f;
ID3D11Device* g_card = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
struct FakeChain {
    ID3D11Texture2D* texture = nullptr;
};
int g_chainsMade = 0;
}  // namespace

namespace logx {
void Write(const char* fmt, ...) {
    char line[1024];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx
namespace buzzrun {
void SetVibration(float v) { g_vibrates = v; }
}  // namespace buzzrun
namespace config {
const Settings& Get() {
    static Settings s;
    return s;
}
}  // namespace config
namespace hands {
int GripHandAwake() { return g_gunHand; }
}  // namespace hands
namespace window {
void ShowPart(int, int, int width, int) { g_partWide = width; }
bool FittedShape(float& shape) {
    shape = 16.0f / 9.0f;
    return true;
}
bool PointAt(float x, float y, int, int) {
    g_pointX = x, g_pointY = y;
    return true;
}
void HoldPointer() {}
Strayed TakeStrayed() { return {}; }
}  // namespace window

XRAPI_ATTR XrResult XRAPI_CALL xrEnumerateSwapchainFormats(XrSession, uint32_t room, uint32_t* count, int64_t* formats) {
    *count = 1;
    if (room)
        formats[0] = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    return XR_SUCCESS;
}
XRAPI_ATTR XrResult XRAPI_CALL xrCreateSwapchain(XrSession, const XrSwapchainCreateInfo* ci, XrSwapchain* chain) {
    D3D11_TEXTURE2D_DESC d{};
    d.Width = ci->width, d.Height = ci->height, d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
    d.Format = static_cast<DXGI_FORMAT>(ci->format), d.BindFlags = D3D11_BIND_RENDER_TARGET;
    auto* c = new FakeChain;
    ++g_chainsMade;
    if (FAILED(g_card->CreateTexture2D(&d, nullptr, &c->texture)))
        return XR_ERROR_RUNTIME_FAILURE;
    *chain = (XrSwapchain)(uintptr_t)c;
    return XR_SUCCESS;
}
XRAPI_ATTR XrResult XRAPI_CALL xrDestroySwapchain(XrSwapchain) { return XR_SUCCESS; }
XRAPI_ATTR XrResult XRAPI_CALL xrEnumerateSwapchainImages(XrSwapchain chain, uint32_t room, uint32_t* count, XrSwapchainImageBaseHeader* images) {
    *count = 1;
    if (room)
        reinterpret_cast<XrSwapchainImageD3D11KHR*>(images)->texture = ((FakeChain*)(uintptr_t)chain)->texture;
    return XR_SUCCESS;
}
XRAPI_ATTR XrResult XRAPI_CALL xrAcquireSwapchainImage(XrSwapchain, const XrSwapchainImageAcquireInfo*, uint32_t* index) {
    *index = 0;
    return XR_SUCCESS;
}
XRAPI_ATTR XrResult XRAPI_CALL xrWaitSwapchainImage(XrSwapchain, const XrSwapchainImageWaitInfo*) { return XR_SUCCESS; }
XRAPI_ATTR XrResult XRAPI_CALL xrReleaseSwapchainImage(XrSwapchain, const XrSwapchainImageReleaseInfo*) { return XR_SUCCESS; }

namespace {

enum class View { kFlat, kEyes };
struct Game {
    double ms = 1000.0;
    bool menu = false, headset = true, focus = true, film = false;  // film: a pretend headset's frames (nothing handed over, the eyes made all the same)
    View view = View::kEyes;
    int pieces = 3;       // of the menu the game draws a frame
    bool maskFirst = false;
    float trigger[2] = {};
    XrVector2f stick{};   // the right one
    bool a = false;       // the button that picks
    menulaser::Vec hand[2] = {{-0.2f, 1.0f, -0.3f}, {0.2f, 1.0f, -0.3f}}, to{0.0f, 1.2f, -5.0f};
    menulaser::Vec eyes{0.0f, 1.2f, 0.0f};
    ID3D11Texture2D *window = nullptr, *depth = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    ID3D11DepthStencilView* stencil = nullptr;
    XrCompositionLayerQuad screen{XR_TYPE_COMPOSITION_LAYER_QUAD};
    // What came of the last frame
    int layers = 0, taken = 0, left = 0;  // pieces taken, and left to the game's own way
    float fire = 0.0f;                    // the right trigger as play has it
    bool button = false;                  // the game's left button

    bool Make() {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = 4800, d.Height = 2400, d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM, d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        D3D11_TEXTURE2D_DESC z = d;
        z.Format = DXGI_FORMAT_D24_UNORM_S8_UINT, z.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        screen.pose = {{0, 0, 0, 1}, {0.0f, 1.2f, -2.5f}}, screen.size = {3.2f, 3.2f}, screen.subImage.imageRect.extent = {2400, 2400};
        return SUCCEEDED(g_card->CreateTexture2D(&d, nullptr, &window)) && SUCCEEDED(g_card->CreateRenderTargetView(window, nullptr, &target)) &&
               SUCCEEDED(g_card->CreateTexture2D(&z, nullptr, &depth)) && SUCCEEDED(g_card->CreateDepthStencilView(depth, nullptr, &stencil));
    }
    void Frame() {
        ms += 1000.0 / 72.0;
        // The game's draws of this frame.
        taken = left = 0;
        const auto piece = [&](bool mask) {
            ID3D11RenderTargetView* none = nullptr;
            g_ctx->OMSetRenderTargets(1, mask ? &none : &target, stencil);
            int drawn = 0;
            const bool took = vrmenu::Take(g_ctx, [&] { ++drawn; });
            (took ? taken : left)++;
            CHECK(drawn == (took ? 1 : 0), "a piece taken is drawn once by it, one refused not at all (%d)", drawn);
        };
        if (menu && view == View::kEyes) {
            if (maskFirst)
                piece(true);
            for (int i = 0; i < pieces; ++i)
                piece(false);
        }
        // input.cpp's Sync
        menustate::g_upNow = menu, menustate::g_lookedAt = GetTickCount64();
        vrmenu::Hands h;
        h.ms = ms, h.dt = 1.0f / 72.0f;
        h.right = stick, h.pick = a;
        for (int i = 0; i < 2; ++i) {
            h.trigger[i] = focus ? trigger[i] : 0.0f;
            h.there[i] = menu && focus;
            const menulaser::Vec back = menulaser::Unit(to - hand[i]) * -1.0f, right = menulaser::Unit(menulaser::Cross({0, 1, 0}, back));
            const menulaser::Turn q = menulaser::FromAxes(right, menulaser::Cross(back, right), back);
            h.aim[i] = {{q.x, q.y, q.z, q.w}, {hand[i].x, hand[i].y, hand[i].z}};
        }
        vrmenu::Step(h);
        fire = h.trigger[1];
        button = vrmenu::Mouse(true, false);
        // xr_runtime.cpp's RenderFrame
        if (view == View::kEyes && (headset || film)) {
            const XrPosef l{{0, 0, 0, 1}, {eyes.x - 0.032f, eyes.y, eyes.z}}, r{{0, 0, 0, 1}, {eyes.x + 0.032f, eyes.y, eyes.z}};
            vrmenu::Eyes(l, r);
        }
        const XrCompositionLayerBaseHeader* list[8] = {};
        layers = vrmenu::Layers((XrSession)8, (XrSpace)8, (XrSpace)16, g_card, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB,
                                view == View::kFlat ? &screen : nullptr, list, headset ? 7 : 0);
    }
    void Run(double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * 72.0); ++i)
            Frame();
    }
    // The panel's painting done (a thread of its own).
    void Painted() {
        for (int i = 0; i < 400 && (!vrmenu::g_panelShown.texture || vrmenu::g_painting || vrmenu::g_repaint); ++i)
            Frame(), Sleep(5);
    }
    void Close() {
        menu = false, trigger[0] = trigger[1] = 0.0f;
        Run(0.2);
    }
    menulaser::Vec Row(int row, float x) {
        return vrmenu::g_panelSheet.Point(x / vrpanel::kWidth, vrpanel::RowBox(row).Middle() / vrpanel::kHeightAll);
    }
    void Pull() {
        trigger[1] = 1.0f, Run(0.15), trigger[1] = 0.0f, Run(0.2);
    }
};

void HeadsetPutOnLater(Game& g) {
    for (const View view : {View::kFlat, View::kEyes}) {
        const char* const name = view == View::kFlat ? "the flat screen" : "both eyes";
        g_log.clear();
        g.view = view, g.headset = false, g.focus = false, g.menu = true;
        g.Run(5.0);
        CHECK(!g.layers && !Said("isn't standing"), "%s: 5 s with the headset on the desk: not given up on", name);
        CHECK(view == View::kFlat || (g.taken == 0 && g.left == g.pieces), "%s: nobody gets the frames: the menu as the game has it, on the monitor (%d taken, %d left)", name,
              g.taken, g.left);
        g.trigger[1] = 0.0f;
        g.headset = g.focus = true;
        g.Run(0.3);
        g.Painted();
        g.to = vrmenu::g_game.Point(0.3f, 0.4f);
        g.Run(0.3);
        CHECK(vrmenu::g_haveGame && g.layers >= 4 && vrmenu::g_line.line, "%s: put on: the panel, the line, the dot, the pointer (%d layers)", name, g.layers);
        g.trigger[1] = 1.0f;
        g.Run(0.1);
        CHECK(g.button && g.fire == 0.0f, "%s: the trigger clicks, and is not play's", name);
        g.trigger[1] = 0.0f;
        // Off the head again with the menu up, and on again.
        g.headset = g.focus = false;
        g.Run(2.0);
        CHECK(!vrmenu::Taking(), "%s: off again: nothing is taken", name);
        g.headset = g.focus = true;
        g.Run(1.5);
        CHECK(vrmenu::g_line.line && !Said("isn't standing"), "%s: on again: the line again", name);
        g.Close();
        CHECK(!g.layers && !vrmenu::Taking(), "%s: closed: no layer", name);
    }
    // Shown, but none of its pieces come: given up on in time, once, and the trigger as before.
    g_log.clear();
    g.view = View::kEyes, g.menu = true, g.pieces = 0;
    g.Run(0.5);
    CHECK(!Said("isn't standing"), "0.5 s: not yet");
    g.trigger[1] = 0.0f, g.Run(1.0);
    CHECK(Said("isn't standing") == 1 && !vrmenu::Taking(), "no piece of it: given up on, said once");
    g.trigger[1] = 0.8f, g.Run(0.1);
    CHECK(vrmenu::Mouse(true, true), "the trigger clicks where the pointer is, as before");
    g.pieces = 3;
    g.Close();
}

void FlatPanel(Game& g) {
    g.view = View::kFlat, g.menu = true, g.headset = true;
    g.Run(0.2);
    const float edge = std::atan2(1.6f, 2.5f) / menulaser::kDeg;
    const menulaser::Vec left = vrmenu::g_panelSheet.Point(0.0f, 0.5f) - g.eyes;
    CHECK(std::atan2(left.x, -left.z) / menulaser::kDeg > edge + 2.0f, "the panel begins at %.1f degrees, the screen ends at %.1f", std::atan2(left.x, -left.z) / menulaser::kDeg, edge);
    // F8 with the menu up: into the room, the game's own piece on its own sheet.
    g.view = View::kEyes;
    g.Run(0.5);
    CHECK(vrmenu::g_wide == 4800 && vrmenu::g_part == menumap::Shown(4800, 2400) && std::fabs(menulaser::Length(vrmenu::g_game.at - g.eyes) - menulaser::kMenuAway) < 0.01f,
          "from the flat screen into the room: its own piece %.2f m away (%d wide)", menulaser::Length(vrmenu::g_game.at - g.eyes), vrmenu::g_wide);
    g.Close();
}

void Recentered(Game& g) {
    g.view = View::kEyes, g.menu = true;
    g.Run(0.4);
    g.Painted();
    g.to = g.Row(vrpanel::kRecenter, 400.0f);
    g.Run(0.4);
    g.Pull();
    CHECK(!vrmenu::TakeRecenter(), "RECENTER picked with the head turned to the panel: not at once");
    g.Painted();
    CHECK(vrmenu::g_panel.ahead == 3 || vrmenu::g_panel.ahead == 2, "its button counts (%d)", vrmenu::g_panel.ahead);
    vrmenu::g_recenterAt -= 2000.0;
    CHECK(!vrmenu::TakeRecenter(), "2 s on: not yet");
    vrmenu::g_recenterAt -= 1100.0;
    CHECK(vrmenu::TakeRecenter() && !vrmenu::TakeRecenter(), "3 s on: once");
    vrmenu::RoomMoved();
    g.eyes = {0.5f, 1.3f, 0.2f};
    g.Run(0.2);
    CHECK(std::fabs(menulaser::Length(vrmenu::g_game.at - g.eyes) - menulaser::kMenuAway) < 0.01f, "the menu ahead of him in the moved room");
    g.eyes = {0.0f, 1.2f, 0.0f};
    g.Close();
}

void SessionGone(Game& g) {
    g.view = View::kEyes, g.menu = true;
    g.Run(0.5);
    CHECK(vrmenu::Taking() && g.taken == g.pieces, "a menu taken");
    // No frame of the mod's any more (the session gone: DrawNoHeadset; or another view).
    vrmenu::g_ranAt = GetTickCount() - menumap::kSaidMs - 20;
    CHECK(!vrmenu::Taking() && !vrmenu::Take(g_ctx, [] { CHECK(false, "a refused piece was drawn"); }), "half a second without a frame: the pieces are the game's again");
    g.Frame();
    CHECK(vrmenu::Taking(), "frames again: taken again");
    g_partWide = 99;
    vrmenu::Drop();
    CHECK(!vrmenu::Taking() && g_partWide == 0, "the session dropped: nothing taken, the window all of the game's picture");
    g.Run(0.5);
    CHECK(vrmenu::Taking() && g.layers > 0, "a new session with the menu still up: there again (%d layers)", g.layers);
    g.Close();
}

void MaskFirst(Game& g) {
    g.view = View::kFlat, g.menu = true, g.Run(0.2), g.Close();
    g_log.clear();
    g.view = View::kEyes;
    for (int menu = 0; menu < 3; ++menu) {
        g.maskFirst = true, g.menu = true;
        g.Run(0.5);
        CHECK(g.taken == g.pieces + 1 && !vrmenu::g_takeBroken && !Said("couldn't be taken"), "menu %d, a mask with no target first: %d of %d taken", menu + 1, g.taken, g.pieces + 1);
        g.Close();
    }
    g.maskFirst = false;
    // One failure is that menu's own.
    ID3D11Texture2D* odd = nullptr;  // (a window's picture of four samples a dot)
    ID3D11RenderTargetView* oddTo = nullptr;
    const D3D11_TEXTURE2D_DESC d{600, 300, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, {4, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
    CHECK(SUCCEEDED(g_card->CreateTexture2D(&d, nullptr, &odd)) && SUCCEEDED(g_card->CreateRenderTargetView(odd, nullptr, &oddTo)), "an odd window");
    g.menu = true, g.Run(0.5);
    g_ctx->OMSetRenderTargets(1, &oddTo, nullptr);
    CHECK(vrmenu::Taking() && !vrmenu::Take(g_ctx, [] { CHECK(false, "a refused piece was drawn"); }), "a piece that can't be taken: the game's own way");
    g.Run(1.0);
    CHECK(!vrmenu::Taking() && !vrmenu::g_haveGame && !g.layers && g.taken == 0 && Said("couldn't be taken into") == 1, "... and that menu left alone after it, said once");
    vrmenu::Let(oddTo), vrmenu::Let(odd);
    g.Close();
    g.menu = true, g.Run(0.5);
    CHECK(vrmenu::g_haveGame && vrmenu::Taking(), "the next one is taken again");
    g.Close();
}

// TANK CONTROLS from the panel to who drives the tank (tankcontrols.h), at once: by the laser's trigger, by the stick, by A; kept for the next start, and set
// back by RETURN TO DEFAULT.
void TankControls(Game& g) {
    g.view = View::kEyes, g.menu = true;
    g.Run(0.4);
    g.Painted();
    const auto word = [](int which) {
        const vrpanel::Box o = vrpanel::OptionBox(vrpanel::kTank, which);
        return vrmenu::g_panelSheet.Point(0.5f * (o.left + o.right) / vrpanel::kWidth, o.Middle() / vrpanel::kHeightAll);
    };
    const auto frames = [&](bool to) {  // how many till it's so
        int n = 0;
        while (tankcontrols::Motion() != to && n < 200)
            g.Frame(), ++n;
        return n;
    };
    CHECK(!tankcontrols::Motion(), "as the mod comes: the thumbsticks alone");
    g_log.clear();
    g.to = word(1), g.Run(0.4);
    CHECK(vrmenu::g_panel.lit == vrpanel::kTank && !tankcontrols::Motion(), "the line on MOTION: its row is lit, nothing picked yet");
    g.trigger[1] = 1.0f;
    const int pulled = frames(true);
    CHECK(pulled <= 2 && Said("TANK CONTROLS MOTION (EXPERIMENTAL) (was THUMBSTICKS") == 1, "the trigger on MOTION: it counts %d frames on, said in the log once", pulled);
    g.trigger[1] = 0.0f, g.Run(0.2);
    CHECK(vrkeep::Read(vrmenu::g_places.beside).choices.value.tank == 1.0f && vrkeep::Read(vrmenu::g_places.copy).choices.set[vrpanel::kTank], "... and kept in both files");
    g.stick = {-1.0f, 0.0f};
    const int back = frames(false);
    g.stick = {}, g.Run(0.1);
    CHECK(back <= 2 && vrkeep::Read(vrmenu::g_places.beside).choices.value.tank == 0.0f, "the stick to the left: THUMBSTICKS (%d frames)", back);
    g.a = true;
    const int picked = frames(true);
    g.a = false, g.Run(0.1);
    CHECK(picked <= 2 && tankcontrols::Motion(), "A: MOTION again (%d frames)", picked);
    // The game started anew: from the files, before any menu is up.
    g.Close();
    tankcontrols::g_motion = false;
    vrkeep::From from;
    vrmenu::g_kept = vrkeep::Start(vrmenu::g_places, from), vrmenu::Use();
    CHECK(tankcontrols::Motion() && from == vrkeep::From::kBeside, "the next start has it from the first frame on");
    g.menu = true, g.Run(0.4), g.Painted();
    g.to = g.Row(vrpanel::kReset, 400.0f), g.Run(0.4);
    g.trigger[1] = 1.0f;
    const int reset = frames(false);
    g.trigger[1] = 0.0f, g.Run(0.2);
    CHECK(reset <= 2 && !vrkeep::Read(vrmenu::g_places.beside).choices.Any(), "RETURN TO DEFAULT: the thumbsticks alone (%d frames)", reset);
    g.Close();
}

void Words(Game& g) {
    g.view = View::kEyes, g.menu = true;
    g.Run(0.4);
    vrmenu::Change({vrpanel::Do::kSet, vrpanel::kTurn, 2.0f});
    vrmenu::Change({vrpanel::Do::kSet, vrpanel::kTurnSpeed, 120.0f});
    vrmenu::Change({vrpanel::Do::kSet, vrpanel::kHeight, 10.0f});
    vrmenu::Change({vrpanel::Do::kSet, vrpanel::kVibration, 0.0f});
    vrmenu::Change({vrpanel::Do::kSet, vrpanel::kVignette, 2.0f});
    vrmenu::Change({vrpanel::Do::kSet, vrpanel::kHud, 1.0f});
    vrmenu::Change({vrpanel::Do::kSet, vrpanel::kTank, 1.0f});
    g.Close();
    const auto chosen = [] {
        return vrmenu::SnapDegrees() == 45.0f && vrmenu::TurnDegrees(266.0f) == 120.0f && std::fabs(vrmenu::Raised() - 0.10f) < 1e-4f && vrmenu::GameHud() == 1 && g_vibrates == 0.0f &&
               tankcontrols::Motion() && vrmenu::Reads();
    };
    const auto none = [] {
        return vrmenu::SnapDegrees() == 0.0f && vrmenu::TurnDegrees(266.0f) == 266.0f && vrmenu::Raised() == 0.0f && vrmenu::GameHud() == -1 &&
               g_vibrates == config::Get().vibration && !tankcontrols::Motion() && !vrmenu::Reads();
    };
    CHECK(chosen(), "the choices count");
    for (const char* word : {"menulaser 0\n", "vrpanel 0\n"}) {
        char text[64];
        strcpy_s(text, word);
        vrmenu::ReadText(text);
        g.Run(0.1);
        CHECK(none(), "%.*s: nothing of what was chosen counts", static_cast<int>(std::strlen(word)) - 1, word);
        CHECK(vrkeep::Read(vrmenu::g_places.beside).choices.set[vrpanel::kTurn], "... and it's still kept");
        vrmenu::ReadText(nullptr);
        g.Run(0.1);
        CHECK(chosen(), "the line gone: they count again");
    }
    // A new session's controllers begin with bf3vr.ini's (input::Init).
    vrmenu::Drop();
    buzzrun::SetVibration(config::Get().vibration);
    g.Run(0.1);
    CHECK(g_vibrates == 0.0f, "a new session: the vibration as chosen (%.1f)", g_vibrates);
    vrmenu::Change({vrpanel::Do::kReset, vrpanel::kReset, 0.0f});
    g.Run(0.1);
    CHECK(none(), "RETURN TO DEFAULT");
}

void LeftHander(Game& g) {
    g.view = View::kEyes, g_gunHand = 0;
    g.Run(0.2);
    g_gunHand = -1;  // (the free hands asleep a moment before the menu is told)
    g.Run(0.3);
    g.menu = true;
    g.Run(0.5);
    CHECK(vrmenu::g_line.line && vrmenu::g_line.hand == 0, "his gun in the left hand: the left points (%d)", vrmenu::g_line.hand);
    g.Close();
    g_gunHand = 1;
    g.Run(2.0);
    g.menu = true, g.Run(0.5), g.trigger[1] = 0.0f, g.Pull(), g.Close();
    g.menu = true, g.Run(0.5);
    CHECK(vrmenu::g_line.hand == 1, "in the right hand, and the right one used last: the right");
    g.Close();
    g_gunHand = -1;
}

void Cost(Game& g) {
    g.view = View::kEyes, g.Run(1.0);
    CHECK(!vrmenu::Reads(), "in play the sticks, A and Windows' front window aren't asked for");
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    double best = 1e9;
    for (int round = 0; round < 5; ++round) {  // (the best of five: the machine is shared)
        QueryPerformanceCounter(&a);
        constexpr int kFrames = 100000;
        const XrPosef eye{{0, 0, 0, 1}, {0, 0, 0}};
        const XrCompositionLayerBaseHeader* list[8];
        for (int i = 0; i < kFrames; ++i) {
            vrmenu::Hands h;
            h.ms = g.ms += 13.9;
            vrmenu::Reads();
            vrmenu::Step(h);
            vrmenu::Eyes(eye, eye);
            vrmenu::Layers(XR_NULL_HANDLE, XR_NULL_HANDLE, XR_NULL_HANDLE, g_card, 0, nullptr, list, 7);
            vrmenu::Window(g_card, nullptr);
            vrmenu::TakeRecenter();
        }
        QueryPerformanceCounter(&b);
        best = std::min(best, 1e6 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(f.QuadPart) / kFrames);
    }
    CHECK(best < 1.0, "a frame of play costs %.3f microseconds", best);
    std::printf("vrmenu.cpp in play: %.3f microseconds a frame\n", best);
}

}  // namespace

int wmain() {
    // Its files in a folder of the test's own, never beside the program: that may be the player's.
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring base = std::wstring(temp) + L"vrmenuruntest" + std::to_wstring(GetCurrentProcessId()) + L"\\";
    CreateDirectoryW(base.c_str(), nullptr);
    CreateDirectoryW((base + L"local").c_str(), nullptr);  // (%LOCALAPPDATA%'s part: the copy goes under it)
    std::call_once(vrmenu::g_keptRead, [&] { vrmenu::g_places = vrkeep::PlacesFor(base, base + L"local"); });
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g_card, nullptr, &g_ctx))) {
        std::printf("no software device\n");
        return 1;
    }
    Game g;
    CHECK(g.Make(), "the game's window");
    g.Run(0.2);
    HeadsetPutOnLater(g);
    FlatPanel(g);
    Recentered(g);
    SessionGone(g);
    MaskFirst(g);
    TankControls(g);
    Words(g);
    LeftHander(g);
    Cost(g);
    DeleteFileW(vrmenu::g_places.beside.c_str()), DeleteFileW(vrmenu::g_places.copy.c_str());
    for (const wchar_t* folder : {L"local\\BF3 VR", L"local", L""})
        RemoveDirectoryW((base + folder).c_str());
    // (A picture of the panel may still be being painted, on a thread of its own: the end of this program would take the painter's tables from under it. In the
    // game there is no such end: Windows stops the other threads before the DLL's own things go.)
    while (vrmenu::g_painting && !vrmenu::g_painting->done.load(std::memory_order_acquire))
        Sleep(1);
    std::printf("vrmenuruntest: %d checks, %d failed\n", g_checks, g_bad);
    return g_bad ? 1 : 0;
}
