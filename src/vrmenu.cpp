#define XR_USE_GRAPHICS_API_D3D11
#include "vrmenu.h"

#include <openxr/openxr_platform.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "buzzrun.h"
#include "config.h"
#include "fullcamshare.h"
#include "hudplace.h"
#include "hands.h"
#include "log.h"
#include "menulaser.h"
#include "menumap.h"
#include "menustate.h"
#include "quaddraw.h"
#include "vignette.h"
#include "resolution.h"
#include "tankcontrols.h"
#include "vrkeep.h"
#include "vrpaint.h"
#include "vrpanel.h"
#include "weaponwords.h"
#include "window.h"

namespace vrmenu {
namespace {

using menulaser::Sheet;
using menulaser::Turn;
using menulaser::Vec;

std::atomic<bool> g_on{true}, g_panelOn{true};

template <class T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
Vec V(const XrVector3f& v) { return {v.x, v.y, v.z}; }
Turn Q(const XrQuaternionf& q) { return {q.x, q.y, q.z, q.w}; }
XrPosef Pose(const Sheet& s) { return {{s.turn.x, s.turn.y, s.turn.z, s.turn.w}, {s.at.x, s.at.y, s.at.z}}; }
double Ms() {
    static const double s_per = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1000.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_per;
}

// ---- What was chosen ----
vrkeep::Kept g_kept;
vrkeep::Places g_places;
std::once_flag g_keptRead;
std::atomic<float> g_snap{0.0f}, g_turnDegrees{0.0f}, g_raise{0.0f};
std::atomic<int> g_gameHud{-1};
bool g_vibrationSet = false;
float g_vibrationTold = -1.0f;  // (below 0: a new session, or none yet: it has bf3vr.ini's)

vrpanel::Values Files() {
    vrpanel::Values v;
    v.turnSpeed = config::Get().turnDegrees;
    v.vibration = std::clamp(config::Get().vibration, 0.0f, 1.0f);
    v.camera = fullcamshare::g_file.load(std::memory_order_relaxed) ? 0.0f : 1.0f;
    v.resolution = static_cast<float>(resolution::StepOf(config::Get().windowSizeFile));
    return v;
}
vrpanel::Values Now() { return vrpanel::Now(g_kept.choices, Files()); }
// RESOLUTION: each eye's picture as the game's next start makes it (this one's is config's windowSize).
int NextSize() {
    const int step = static_cast<int>(std::lround(Now().resolution));
    return step >= 0 && step < resolution::kSteps ? resolution::kSize[step] : config::Get().windowSizeFile;
}

// The choices to where they are used.
void Use() {
    const vrpanel::Values v = Now();
    g_snap = v.turn > 1.5f ? 45.0f : v.turn > 0.5f ? 30.0f : 0.0f;
    g_turnDegrees = g_kept.choices.set[vrpanel::kTurnSpeed] ? v.turnSpeed : 0.0f;
    g_raise = v.height * 0.01f;
    g_gameHud = g_kept.choices.set[vrpanel::kHud] ? (v.hud > 0.5f ? 1 : 0) : -1;
    hudplace::g_picked.store(g_gameHud.load(std::memory_order_relaxed), std::memory_order_relaxed);  // (the corner panels, the names, the arcs; skin.cpp the hit marker)
    fullcamshare::g_picked.store(g_kept.choices.set[vrpanel::kCamera] ? (v.camera > 0.5f ? 0 : 1) : -1, std::memory_order_relaxed);  // (the jet's targeting pod, the drone)
    tankcontrols::g_motion.store(v.tank > 0.5f, std::memory_order_relaxed);  // (the tank's inside: cabinrun.cpp asks once a frame)
    if (g_kept.choices.set[vrpanel::kVibration] || g_vibrationSet) {
        g_vibrationSet = g_kept.choices.set[vrpanel::kVibration];
        if (v.vibration != g_vibrationTold)
            buzzrun::SetVibration(v.vibration);
        g_vibrationTold = v.vibration;
    }
}

// "menulaser 0" or "vrpanel 0": what was chosen is laid aside, for there is no panel left to undo it on; back with the word.
vrpanel::Choices g_aside;
bool g_laidAside = false;
bool LayAside() {  // (true: changed)
    const bool off = !g_on.load(std::memory_order_relaxed) || !g_panelOn.load(std::memory_order_relaxed);
    if (off == g_laidAside)
        return false;
    g_laidAside = off;
    std::swap(g_aside, g_kept.choices);
    Use();
    if (off ? g_aside.Any() : g_kept.choices.Any())
        Log("VR settings: what was chosen on the panel %s", off ? "is laid aside with it: all as bf3vr.ini and weapon.txt have it" : "counts again");
    return true;
}

const char* FilesSaid(int files) {
    return files == 2 ? "kept, and its copy" : files == 1 ? "kept in one of its two files only" : "NOT kept: neither file could be written";
}

void ReadKept() {
    wchar_t path[MAX_PATH] = L"";
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&ReadKept), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring folder = path;
    const size_t slash = folder.find_last_of(L"\\/");
    folder.resize(slash == std::wstring::npos ? 0 : slash + 1);
    g_places = vrkeep::PlacesFor(folder, vrkeep::Local());
    vrkeep::From from;
    g_kept = vrkeep::Start(g_places, from);
    std::string said;
    for (int i = 0; i < vrpanel::kSettings; ++i)
        if (g_kept.choices.set[i])
            said += std::string(said.empty() ? "" : ", ") + vrpanel::Name(i) + " " + vrpanel::Word(i, vrpanel::Of(g_kept.choices.value, i));
    if (from != vrkeep::From::kNone)
        Log("VR settings: %s, kept from before (%s)", said.empty() ? "nothing chosen, all as bf3vr.ini has it" : said.c_str(),
            from == vrkeep::From::kBeside ? "bf3vr.panel.ini beside bf3vr.ini" : "the copy in %LOCALAPPDATA%\\BF3 VR: a new folder, or the file beside bf3vr.ini gone");
    Use();
}

// ---- The panel and the laser ----
vrpanel::State g_panel;
int g_pressed = -1;  // RECENTER or RETURN TO DEFAULT just done
double g_pressedAt = 0.0;
bool g_repaint = true;
double g_recenterAt = 0.0;  // RECENTER picked: done then (0: none)

menulaser::State g_laser;
menulaser::Out g_line;
menulaser::Grips g_grips;
double g_lineAt = -1e9, g_menuAt = 0.0;
menulaser::Standing g_stand;
int g_unshown = 1000;       // frames since one was really given to the headset, or made for a film
double g_leftGunAt = -1e9;  // the gun last in the left hand
bool g_menuWas = false, g_works = false, g_button = false;
bool g_panelFocus = false, g_panelStick = false;
int g_rowLit = -1;
int g_clicks = 0, g_misses = 0;
float g_stickHeld[2] = {};  // the stick's way as last taken
double g_stickAgain = 0.0;
bool g_pickWas = false;
double g_missedSaid = -1e9;

float g_dark = 0.0f;  // the vignette's share now

// The sheets, in the room.
bool g_haveGame = false, g_havePanel = false, g_flat = false, g_place = true;
Sheet g_game, g_panelSheet;
menumap::Rect g_part, g_ui;  // the piece of the game's picture g_game shows, and its interface
int g_wide = 0, g_tall = 0;  // the game's picture
bool g_haveEyes = false;
XrPosef g_eyes[2]{};

void Change(const vrpanel::Change& c) {
    if (c.what == vrpanel::Do::kNothing)
        return;
    g_repaint = true;
    if (c.what == vrpanel::Do::kRecenter) {
        g_recenterAt = Ms() + vrpanel::kAheadMs;
        Log("VR settings: RECENTER: straight ahead is where the head looks %.0f s from now", vrpanel::kAheadMs / 1000.0);
        return;
    }
    const vrpanel::Values was = Now();
    vrpanel::Apply(g_kept.choices, c);
    Use();
    // (A slider held: kept as it's let go, not at every step of it.)
    if (g_panel.sliding >= 0 && c.what == vrpanel::Do::kSet)
        return;
    const char* const where = FilesSaid(vrkeep::Save(g_places, g_kept));
    if (c.what == vrpanel::Do::kReset) {
        g_pressed = c.row, g_pressedAt = Ms();
        Log("VR settings: RETURN TO DEFAULT: nothing chosen any more, all as bf3vr.ini and weapon.txt have it (%s)", where);
    } else {
        Log("VR settings: %s %s (was %s; %s)", vrpanel::Name(c.row), vrpanel::Word(c.row, c.value).c_str(), vrpanel::Word(c.row, vrpanel::Of(was, c.row)).c_str(), where);
    }
    if (was.resolution != Now().resolution)
        Log("VR settings: RESOLUTION: each eye's picture %d pixels from the game's next start (%d in this one)", NextSize(), config::Get().windowSize);
}
void SliderLet() {
    const int row = g_panel.sliding;
    vrpanel::Let(g_panel);
    if (row < 0 || !g_kept.choices.set[row])
        return;
    Log("VR settings: %s %s (%s)", vrpanel::Name(row), vrpanel::Word(row, vrpanel::Of(Now(), row)).c_str(), FilesSaid(vrkeep::Save(g_places, g_kept)));
}

// The sticks and A on the panel. True: they were its.
bool PanelStick(const Hands& h) {
    const bool pick = h.pick && !g_pickWas;
    const XrVector2f s = std::fabs(h.left.x) + std::fabs(h.left.y) >= std::fabs(h.right.x) + std::fabs(h.right.y) ? h.left : h.right;
    const float x = std::fabs(s.x) > 0.6f && std::fabs(s.x) > std::fabs(s.y) ? (s.x > 0 ? 1.0f : -1.0f) : 0.0f;
    const float y = std::fabs(s.y) > 0.6f && x == 0.0f ? (s.y > 0 ? 1.0f : -1.0f) : 0.0f;
    const bool moved = x != g_stickHeld[0] || y != g_stickHeld[1];
    const bool go = (x != 0.0f || y != 0.0f) && (moved || h.ms >= g_stickAgain);
    if (go)
        g_stickAgain = h.ms + (moved ? 450.0 : 110.0);
    g_stickHeld[0] = x, g_stickHeld[1] = y;
    if (!g_panelFocus)
        return false;
    const vrpanel::Values now = Now();
    const bool any = g_kept.choices.Any();
    if (go && y != 0.0f) {
        vrpanel::StickRow(g_panel, y > 0 ? -1 : 1, now, any);
        g_repaint = true;
    } else if (go) {
        Change(vrpanel::StickSide(g_panel, x > 0 ? 1 : -1, now, any));
    }
    if (pick)
        Change(vrpanel::StickPick(g_panel, now, any));
    return true;
}

// ---- The game's menu taken ----
std::atomic<bool> g_taking{false};
std::atomic<DWORD> g_ranAt{0};  // when Layers last ran: a session gone, or another view, and nothing is taken any more
ID3D11Texture2D* g_menu = nullptr;
ID3D11RenderTargetView* g_menuTo = nullptr;
ID3D11ShaderResourceView* g_menuFrom = nullptr;
int g_taken = 0;    // pieces of this frame
int g_without = 0;  // frames since one had any
bool g_takeBroken = false;

void DropMenu() { Let(g_menuTo), Let(g_menuFrom), Let(g_menu); }

// The picture the menu is drawn into, as the window's own.
bool MakeMenu(ID3D11DeviceContext* ctx, ID3D11RenderTargetView* window) {
    ID3D11Resource* resource = nullptr;
    window->GetResource(&resource);
    ID3D11Texture2D* its = nullptr;
    if (resource)
        resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&its));
    Let(resource);
    if (!its)
        return false;
    D3D11_TEXTURE2D_DESC d;
    its->GetDesc(&d);
    Let(its);
    D3D11_TEXTURE2D_DESC have{};
    if (g_menu)
        g_menu->GetDesc(&have);
    if (g_menu && have.Width == d.Width && have.Height == d.Height && have.Format == d.Format)
        return true;
    DropMenu();
    if (d.SampleDesc.Count != 1 || d.ArraySize != 1)
        return false;
    D3D11_RENDER_TARGET_VIEW_DESC view;
    window->GetDesc(&view);
    d.MipLevels = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    d.CPUAccessFlags = d.MiscFlags = 0;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    D3D11_RENDER_TARGET_VIEW_DESC to{};
    to.Format = view.Format;
    to.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
    const bool ok = SUCCEEDED(device->CreateTexture2D(&d, nullptr, &g_menu)) && SUCCEEDED(device->CreateRenderTargetView(g_menu, &to, &g_menuTo)) &&
                    SUCCEEDED(device->CreateShaderResourceView(g_menu, nullptr, &g_menuFrom));
    Let(device);
    if (!ok) {
        DropMenu();
        return false;
    }
    g_wide = static_cast<int>(d.Width), g_tall = static_cast<int>(d.Height);
    return true;
}

// ---- The pictures handed to the headset ----
struct Shown {
    vrpaint::Picture dots;
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    XrSwapchain chain = XR_NULL_HANDLE;
    std::vector<XrSwapchainImageD3D11KHR> images;
    int chainWide = 0, chainTall = 0;
    int64_t chainFormat = 0;
    bool put = false;  // the chain holds what the texture does
    bool broken = false;
    XrCompositionLayerQuad layer{XR_TYPE_COMPOSITION_LAYER_QUAD};  // (kept: the handing over may still read it as the next frame begins)
};
Shown g_menuShown, g_panelShown, g_beam, g_dot, g_wand, g_vignette;
int g_vignetteKind = 0;
int64_t g_format = 0;  // of the mod's own pictures

int64_t Format(XrSession session) {
    if (g_format)
        return g_format;
    uint32_t count = 0;
    xrEnumerateSwapchainFormats(session, 0, &count, nullptr);
    std::vector<int64_t> formats(count);
    xrEnumerateSwapchainFormats(session, count, &count, formats.data());
    for (const int64_t f : {static_cast<int64_t>(DXGI_FORMAT_B8G8R8A8_UNORM_SRGB), static_cast<int64_t>(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)})
        if (!g_format && std::find(formats.begin(), formats.end(), f) != formats.end())
            g_format = f;
    return g_format;
}

// The painted dots into a texture of the mod's own (for the films), blue first.
bool Upload(ID3D11Device* device, Shown& s) {
    if (s.dots.dots.empty())
        return false;
    s.put = false;
    ID3D11DeviceContext* c = nullptr;
    device->GetImmediateContext(&c);
    if (!s.texture) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = static_cast<UINT>(s.dots.width), d.Height = static_cast<UINT>(s.dots.height);
        d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(device->CreateTexture2D(&d, nullptr, &s.texture)) || FAILED(device->CreateShaderResourceView(s.texture, nullptr, &s.view)))
            Let(s.view), Let(s.texture);
    }
    if (s.texture)
        c->UpdateSubresource(s.texture, 0, nullptr, s.dots.dots.data(), static_cast<UINT>(s.dots.width) * 4, 0);
    Let(c);
    return s.texture != nullptr;
}

bool Chain(XrSession session, Shown& s, int64_t format, int width, int height) {
    if (s.chain != XR_NULL_HANDLE && s.chainWide == width && s.chainTall == height && s.chainFormat == format)
        return true;
    if (s.broken)
        return false;
    if (s.chain != XR_NULL_HANDLE)
        xrDestroySwapchain(s.chain);
    s.chain = XR_NULL_HANDLE;
    s.put = false;
    XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    ci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
    ci.format = format;
    ci.sampleCount = ci.faceCount = ci.arraySize = ci.mipCount = 1;
    ci.width = static_cast<uint32_t>(width), ci.height = static_cast<uint32_t>(height);
    uint32_t count = 0;
    if (!format || XR_FAILED(xrCreateSwapchain(session, &ci, &s.chain)) || XR_FAILED(xrEnumerateSwapchainImages(s.chain, 0, &count, nullptr))) {
        s.broken = true;
        s.chain = XR_NULL_HANDLE;
        Log("VR menu: a picture of %dx%d for the headset couldn't be made (format %lld)", width, height, static_cast<long long>(format));
        return false;
    }
    s.images.assign(count, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
    xrEnumerateSwapchainImages(s.chain, count, &count, reinterpret_cast<XrSwapchainImageBaseHeader*>(s.images.data()));
    s.chainWide = width, s.chainTall = height, s.chainFormat = format;
    return true;
}

// The next image of a chain filled.
template <class Fill>
bool Put(ID3D11Device* device, Shown& s, const Fill& fill) {
    uint32_t index = 0;
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wait.timeout = 100000000;  // 0.1 s
    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    if (XR_FAILED(xrAcquireSwapchainImage(s.chain, &acquire, &index)))
        return false;
    const bool got = index < s.images.size() && xrWaitSwapchainImage(s.chain, &wait) == XR_SUCCESS;
    if (got) {
        ID3D11DeviceContext* c = nullptr;
        device->GetImmediateContext(&c);
        fill(c, s.images[index].texture);
        Let(c);
    }
    return XR_SUCCEEDED(xrReleaseSwapchainImage(s.chain, &release)) && got;
}
bool PutDots(XrSession session, ID3D11Device* device, Shown& s) {
    if (s.dots.dots.empty() || !Chain(session, s, Format(session), s.dots.width, s.dots.height))
        return false;
    if (s.put)
        return true;
    return s.put = Put(device, s, [&](ID3D11DeviceContext* c, ID3D11Texture2D* to) {
               if (g_format != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) {
                   c->UpdateSubresource(to, 0, nullptr, s.dots.dots.data(), static_cast<UINT>(s.dots.width) * 4, 0);
                   return;
               }
               std::vector<uint32_t> red(s.dots.dots);
               for (uint32_t& d : red)
                   d = (d & 0xFF00FF00u) | (d & 0xFFu) << 16 | (d >> 16 & 0xFFu);
               c->UpdateSubresource(to, 0, nullptr, red.data(), static_cast<UINT>(s.dots.width) * 4, 0);
           });
}
const XrCompositionLayerBaseHeader* Quad(Shown& s, XrSpace space, const Sheet& sheet, bool alpha, const XrRect2Di* part = nullptr) {
    s.layer = {XR_TYPE_COMPOSITION_LAYER_QUAD};
    s.layer.layerFlags = alpha ? XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT : 0;
    s.layer.space = space;
    s.layer.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    s.layer.subImage.swapchain = s.chain;
    s.layer.subImage.imageRect = part ? *part : XrRect2Di{{0, 0}, {s.chainWide, s.chainTall}};
    s.layer.pose = Pose(sheet);
    s.layer.size = {sheet.width, sheet.height};
    return reinterpret_cast<const XrCompositionLayerBaseHeader*>(&s.layer);
}

Vec Head() { return g_haveEyes ? (V(g_eyes[0].position) + V(g_eyes[1].position)) * 0.5f : Vec{}; }

// The line and its dot now: gone while the stick has the row, or with nothing read of the hands for a moment.
bool LineNow(Sheet& beam, Sheet& dot, bool& onSheet) {
    if (!g_line.line || Ms() - g_lineAt > 200.0 || g_line.resting)
        return false;
    onSheet = g_line.on != menulaser::On::kNothing;
    return menulaser::Line(g_line, g_line.on == menulaser::On::kPanel ? g_panelSheet : g_game, Head(), beam, dot);
}

// The panel's painting takes some 10 to 40 ms: on a thread of its own, one at a time, the last picture shown meanwhile.
struct Painting {
    vrpanel::Values now;
    bool any = false;
    vrpanel::State state;
    int pressed = -1;
    vrpaint::Picture out;
    bool ok = false;
    std::atomic<bool> done{false};
};
Painting* g_painting = nullptr;

// The pointer in the pointing hand: there while the stick has the row too.
bool WandNow(Sheet& s) { return g_line.line && Ms() - g_lineAt <= 200.0 && menulaser::Wand(g_line, Head(), s); }

bool Paint(ID3D11Device* device) {
    if (const int ahead = vrpanel::AheadIn(Ms(), g_recenterAt); ahead != g_panel.ahead)
        g_panel.ahead = ahead, g_repaint = true;
    if (g_pressed >= 0 && Ms() - g_pressedAt > 1200.0)
        g_pressed = -1, g_repaint = true;
    if (g_painting && g_painting->done.load(std::memory_order_acquire)) {
        if (g_painting->ok) {
            g_panelShown.dots = std::move(g_painting->out);
            Upload(device, g_panelShown);
        } else if (!g_panelShown.broken) {
            g_panelShown.broken = true;
            Log("VR menu: the VR SETTINGS panel couldn't be painted: the game's menu alone");
        }
        delete g_painting;
        g_painting = nullptr;
    }
    if (!g_painting && !g_panelShown.broken && (g_repaint || !g_panelShown.texture)) {
        g_repaint = false;
        g_panel.restart = NextSize() != config::Get().windowSize;
        try {
            g_painting = new Painting{Now(), g_kept.choices.Any(), g_panel, g_pressed};
            std::thread([p = g_painting] {
                try {
                    p->ok = vrpaint::Panel(p->out, p->now, p->any, p->state, p->pressed);
                } catch (...) {  // (no memory for it: not painted, never the game's end)
                    p->ok = false;
                }
                p->done.store(true, std::memory_order_release);
            }).detach();
        } catch (...) {  // (no memory or no thread: the panel as it was)
            delete g_painting;
            g_painting = nullptr;
        }
    }
    if (!g_beam.texture) {
        vrpaint::Beam(g_beam.dots);
        vrpaint::Dot(g_dot.dots);
        vrpaint::Wand(g_wand.dots);
        if (!Upload(device, g_beam) || !Upload(device, g_dot) || !Upload(device, g_wand))
            return false;
    }
    return true;
}

// Where the sheets stand this frame.
void Place(const XrCompositionLayerQuad* screen, int wide, int tall) {
    constexpr float kShape = vrpanel::kWidth / vrpanel::kHeightAll;
    if (screen) {
        // The flat screen: the whole of the game's picture where it hangs.
        g_flat = true;
        g_wide = wide, g_tall = tall;
        g_part = {0, 0, wide, tall};
        g_ui = menumap::Interface(wide, tall);
        g_game = {Q(screen->pose.orientation), V(screen->pose.position), screen->size.width, screen->size.height};
        // (Right of all of the screen, not of its interface alone: the artwork reaches its edges.)
        g_panelSheet = menulaser::PlacePanel(g_game, std::max(0.5f, std::fabs(screen->pose.position.z)), 1.0f, kShape);
        g_haveGame = g_havePanel = true;
        g_place = false;
        return;
    }
    g_place = g_place || g_flat;  // (F8 with a menu up: from the flat screen into the room)
    g_flat = false;
    if (!g_place || !g_haveEyes)
        return;
    g_place = false;
    g_part = menumap::Shown(g_wide, g_tall);
    g_ui = menumap::Interface(g_wide, g_tall);
    const Vec head = Head();
    g_game = menulaser::PlaceMenu(head, Q(g_eyes[0].orientation), static_cast<float>(g_part.width) / g_part.height,
                                  g_panelOn.load(std::memory_order_relaxed) ? menulaser::kPairLeft : 0.0f);
    g_panelSheet = menulaser::PlacePanel(g_game, menulaser::kMenuAway, static_cast<float>(g_ui.x + g_ui.width - g_part.x) / g_part.width, kShape);
    g_haveGame = g_havePanel = true;
    const Vec to = g_game.at - head;
    Log("VR menu: the game's menu stands still in the room, %.2f m ahead (%.0f degrees left and %.0f up of the room's middle), %dx%d of its %dx%d picture; VR SETTINGS "
        "to its right",
        menulaser::Length(to), std::atan2(-to.x, -to.z) / menulaser::kDeg, std::asin(to.y / menulaser::Length(to)) / menulaser::kDeg, g_part.width, g_part.height, g_wide,
        g_tall);
}

// Everything shown this frame in its order.
int Gather(quaddraw::Quad* q) {
    int n = 0;
    const float w = static_cast<float>(g_wide), h = static_cast<float>(g_tall);
    if (g_haveGame && !g_flat && g_menuFrom)
        q[n++] = {g_menuFrom, g_game, g_part.x / w, g_part.y / h, (g_part.x + g_part.width) / w, (g_part.y + g_part.height) / h, true};
    if (g_havePanel && g_panelOn.load(std::memory_order_relaxed) && g_panelShown.view)
        q[n++] = {g_panelShown.view, g_panelSheet};
    Sheet beam, dot;
    bool on = false;
    if (LineNow(beam, dot, on)) {
        q[n++] = {g_beam.view, beam};
        if (on)
            q[n++] = {g_dot.view, dot};
    }
    if (Sheet wand; WandNow(wand))
        q[n++] = {g_wand.view, wand};
    return n;
}
XrRect2Di VignettePart(int step) {
    const int i = std::clamp(step, 1, vignette::kSteps) - 1, c = vrpaint::kVignetteCell;
    return {{(i % vrpaint::kVignetteAcross) * c + 1, (i / vrpaint::kVignetteAcross) * c + 1}, {c - 2, c - 2}};
}
Sheet VignetteSheet() {  // before the head, far enough off that both eyes have it alike
    constexpr float kFar = 10.0f;
    Sheet s;
    s.at = {0.0f, 0.0f, -kFar};
    s.width = s.height = 2.0f * kFar * std::tan(vrpaint::kVignetteHalf * menulaser::kDeg) * (vrpaint::kVignetteCell - 2) / vrpaint::kVignetteCell;
    return s;
}
bool PaintVignette(ID3D11Device* device) {
    const int kind = static_cast<int>(Now().vignette);
    if (kind && (kind != g_vignetteKind || !g_vignette.texture)) {
        g_vignetteKind = kind;
        vrpaint::Vignette(g_vignette.dots, kind);
        return Upload(device, g_vignette);
    }
    return g_vignette.texture != nullptr;
}

}  // namespace

void ReadText(char* text) {
    bool on = true, panel = true;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        int value = 1;
        if (const char* at = weaponwords::WordAt(line, "menulaser")) {
            on = std::sscanf(at + std::strlen("menulaser"), "%d", &value) != 1 || value != 0;
            std::memset(line, ' ', n);
        } else if (const char* p = weaponwords::WordAt(line, "vrpanel")) {
            panel = std::sscanf(p + std::strlen("vrpanel"), "%d", &value) != 1 || value != 0;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    if (g_on.exchange(on) != on)
        Log("VR menu: %s", on ? "on again (weapon.txt menulaser 1, or no line)" : "off (weapon.txt menulaser 0): the game's menus as they were, no laser, no VR SETTINGS and nothing of what was chosen there");
    if (g_panelOn.exchange(panel) != panel)
        Log("VR menu: the VR SETTINGS panel %s", panel ? "on again" : "left out (weapon.txt vrpanel 0)");
}

bool Taking() { return g_taking.load(std::memory_order_relaxed) && GetTickCount() - g_ranAt.load(std::memory_order_relaxed) < menumap::kSaidMs; }

bool Take(ID3D11DeviceContext* ctx, const std::function<void()>& draw) {
    if (!Taking() || ctx->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        return false;
    ID3D11RenderTargetView* rtv[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv, &dsv);
    // (A mask alone, drawn with no target bound: into the depth and stencil only, over the whole picture alike; before the menu's first piece as the game has it.)
    const bool mask = !rtv[0] && dsv;
    const bool ok = mask || (rtv[0] && ((g_menu && g_taken > 0) || MakeMenu(ctx, rtv[0])));
    if (ok) {
        if (!g_taken && !mask) {
            const float glass[4] = {0.010f, 0.045f, 0.080f, 1.0f};
            ctx->ClearRenderTargetView(g_menuTo, glass);
        }
        D3D11_VIEWPORT ports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
        UINT count = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
        ctx->RSGetViewports(&count, ports);
        // (Over the whole picture, whatever an effect before it left set.)
        const D3D11_VIEWPORT whole{0.0f, 0.0f, static_cast<float>(g_wide), static_cast<float>(g_tall), count ? ports[0].MinDepth : 0.0f, count ? ports[0].MaxDepth : 1.0f};
        if (g_menu)
            ctx->RSSetViewports(1, &whole);
        if (!mask)
            ctx->OMSetRenderTargets(1, &g_menuTo, dsv);
        draw();
        ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv, dsv);
        ctx->RSSetViewports(count, ports);
        g_taken += !mask;
    } else if (!g_takeBroken) {
        g_takeBroken = true;
        g_taking = g_haveGame = g_havePanel = false;
        Log("VR menu: the game's menu couldn't be taken into a picture of its own: it stays as it was, and the laser off with it");
    }
    for (ID3D11RenderTargetView*& r : rtv)
        Let(r);
    Let(dsv);
    return ok;
}

bool Reads() { return g_menuWas || g_dark > 0.0f || g_kept.choices.set[vrpanel::kVignette] || (g_on.load(std::memory_order_relaxed) && menustate::Up()); }

void Step(Hands& h) {
    std::call_once(g_keptRead, ReadKept);
    if (LayAside())
        g_repaint = true;
    if (g_vibrationTold < 0.0f && g_kept.choices.set[vrpanel::kVibration])
        Use();  // (a new session's controllers have bf3vr.ini's again)
    const bool up = g_on.load(std::memory_order_relaxed) && menustate::Up();
    h.tick = -1;
    if (!g_menuWas && hands::GripHandAwake() == 0)
        g_leftGunAt = h.ms;
    if (!up && !g_menuWas && !menulaser::OwnsAny(g_laser) && !g_grips.kept[0] && !g_grips.kept[1]) {
        g_button = g_works = g_panelStick = false;
        // The vignette, in play.
        const int kind = g_kept.choices.set[vrpanel::kVignette] ? static_cast<int>(g_kept.choices.value.vignette) : 0;
        if (kind || g_dark > 0.0f) {
            const float walk = std::sqrt(h.left.x * h.left.x + h.left.y * h.left.y), turn = g_snap > 0.0f ? 0.0f : h.right.x;
            const float swing = fullcamshare::g_swing.load(std::memory_order_relaxed);  // (0 to 1 at the pod's or the drone's camera, fullcam.h: a seat, but it swings the world past him)
            g_dark = vignette::Ease(g_dark, !kind ? 0.0f : swing >= 0.0f ? swing : h.scene ? 0.0f : vignette::Wanted(walk, turn), h.dt);
        }
        return;
    }
    if (up && !g_menuWas) {
        g_menuAt = h.ms;
        g_clicks = g_misses = 0;
        g_stand = {};
        g_takeBroken = g_panelFocus = false;
        g_panel = {};
        g_repaint = g_place = true;
        g_rowLit = -1;
        g_haveGame = g_havePanel = false;
        g_dark = 0.0f;
    }
    // The laser works with the game's menu standing in the room; not there after 0.7 s of frames the headset got, everything is as before it till this menu
    // goes (menulaser::Stand). With no frame got (the headset on the desk) all is as before it too, till one is.
    const bool shown = g_unshown < 18;
    if (up && menulaser::Stand(g_stand, h.ms, shown, g_haveGame))
        Log("VR menu: the game's menu isn't standing in the room after 0.7 s (%s): the trigger clicks where the game's pointer is, as before",
            g_takeBroken ? "it couldn't be taken" : "none of its pieces drawn, or no picture for the headset");
    menulaser::In in;
    in.ms = h.ms, in.dt = h.dt;
    in.menu = up && shown && !g_stand.gaveUp;
    in.leftFirst = h.ms - g_leftGunAt < 1500.0;  // (the free hands may sleep a moment before the menu is told)
    for (int i = 0; i < 2; ++i) {
        in.hand[i].there = h.there[i];
        in.hand[i].from = V(h.aim[i].position);
        in.hand[i].way = menulaser::Rotate(Q(h.aim[i].orientation), {0.0f, 0.0f, -1.0f});
        in.hand[i].pull = h.trigger[i];
    }
    in.game = g_haveGame ? &g_game : nullptr;
    in.panel = g_havePanel && g_panelOn.load(std::memory_order_relaxed) ? &g_panelSheet : nullptr;
    const auto pushed = [](const XrVector2f& s) { return std::fabs(s.x) > 0.5f || std::fabs(s.y) > 0.5f; };
    in.stick = pushed(h.left) || pushed(h.right) || h.pick;
    g_line = menulaser::Step(g_laser, in);
    g_lineAt = Ms();
    g_works = in.menu && (h.there[0] || h.there[1]);
    g_button = g_line.button;

    if (in.menu) {
        // Whose the sticks are: the panel's while the line last lay on it.
        if (g_line.on != menulaser::On::kNothing && !g_line.resting) {
            const bool panel = g_line.on == menulaser::On::kPanel;
            if (!panel && g_panel.lit >= 0)
                g_panel.lit = -1, g_repaint = true;
            g_panelFocus = panel;
        }
        g_panelFocus = g_panelFocus && in.panel;
        int row = g_rowLit;
        if (g_line.on == menulaser::On::kPanel && !g_line.resting) {
            const int at = g_panel.sliding >= 0 ? g_panel.sliding : vrpanel::RowAt(g_line.u * vrpanel::kWidth, g_line.v * vrpanel::kHeightAll);
            if (at != g_panel.lit)
                g_panel.lit = at, g_repaint = true;
            row = at >= 0 && vrpanel::Live(at, Now(), g_kept.choices.Any()) ? 100 + at : -1;
        }
        const float px = g_line.panelU * vrpanel::kWidth, py = g_line.panelV * vrpanel::kHeightAll;
        if (g_line.press)
            Change(vrpanel::Press(g_panel, px, py, Now(), g_kept.choices.Any()));
        else if (g_line.hold)
            Change(vrpanel::Hold(g_panel, px, Now()));
        if (g_line.let)
            SliderLet();
        g_panelStick = PanelStick(h);
        if (g_line.move) {
            float x, y;
            menumap::ToPicture(g_part, g_line.moveU, g_line.moveV, x, y);
            window::HoldPointer();
            window::PointAt(x, y, g_wide, g_tall);
            row = menumap::RowAt(g_ui, x, y);
            if (g_line.clicked) {
                ++g_clicks;
                Log("VR menu: the %s trigger clicks the game's menu at (%.0f, %.0f) of its %dx%d (row %d)", g_line.hand ? "right" : "left", x - g_ui.x, y - g_ui.y,
                    g_ui.width, g_ui.height, row + 1);
            }
        }
        if (row != g_rowLit) {
            g_rowLit = row;
            if (row >= 0)
                h.tick = g_line.hand;
        }
        if (g_line.missed) {
            ++g_misses;
            if (h.ms - g_missedSaid > 2000.0) {
                g_missedSaid = h.ms;
                Log("VR menu: a trigger pulled with the line on neither the menu nor the panel: nothing clicked");
            }
        }
        if (g_line.took)
            Log("VR menu: the laser is the %s hand's now", g_line.hand ? "right" : "left");
    } else {
        g_panelStick = false;
        if (g_panel.sliding >= 0)
            SliderLet();
    }
    g_pickWas = h.pick;
    if (!up && g_menuWas) {
        const window::Strayed strayed = window::TakeStrayed();
        Log("VR menu: closed after %.1f s (%d clicks on the game's menu, %d pulls beside both); the triggers and grips are play's again as each is let go or closed anew; "
            "the pointer: %d of the game's own moves of it left out, found away from the line %d times (%d pixels at most) and put back",
            (h.ms - g_menuAt) / 1000.0, g_clicks, g_misses, strayed.leftOut, strayed.away, strayed.most);
        g_haveGame = g_havePanel = false;
    }
    for (int i = 0; i < 2; ++i) {
        h.grip[i] = menulaser::KeepGrip(g_grips, i, up, g_menuWas, h.grip[i]);
        if (Owns(i))
            h.trigger[i] = 0.0f;
    }
    g_menuWas = up;
}

bool Owns(int hand) { return (g_works || !g_laser.up) && menulaser::Owns(g_laser, hand); }
bool Mouse(bool fire, bool down) {
    if (!menulaser::OwnsAny(g_laser) || (g_laser.up && !g_works))
        return down;
    if (g_laser.up)
        return fire && g_button;
    return down && !g_laser.guard[fire ? 1 : 0];  // (after it: held up till the trigger still down from it was let go)
}
bool PanelHasStick() { return g_panelStick; }

float SnapDegrees() { return g_menuWas ? 0.0f : g_snap.load(std::memory_order_relaxed); }
float TurnDegrees(float ini) {
    const float v = g_turnDegrees.load(std::memory_order_relaxed);
    return v > 0.0f ? v : ini;
}
float Raised() { return g_raise.load(std::memory_order_relaxed); }
int GameHud() { return g_gameHud.load(std::memory_order_relaxed); }

void Eyes(const XrPosef& left, const XrPosef& right) {
    g_unshown = 0;
    if (!g_menuWas && g_dark <= 0.0f)
        return;
    g_eyes[0] = left, g_eyes[1] = right;
    g_haveEyes = true;
    if (!Taking())
        return;
    if (g_taken) {
        g_without = 0;
        Place(nullptr, 0, 0);
    } else if (++g_without > 10) {
        g_haveGame = g_havePanel = false, g_place = true;
    }
}

void IntoEyes(ID3D11Device* device, ID3D11Texture2D* back, const XrFovf& left, const XrFovf& right, bool ring) {
    const int step = ring ? vignette::StepOf(g_dark) : 0;
    const bool menu = g_menuWas && g_haveGame;
    if ((!menu && !step) || !g_haveEyes || !back)
        return;
    quaddraw::Quad q[6];
    int n = 0;
    if (step && PaintVignette(device)) {
        Sheet s = VignetteSheet();
        s.turn = Q(g_eyes[0].orientation);
        s.at = Head() + menulaser::Rotate(s.turn, s.at);
        const XrRect2Di r = VignettePart(step);
        const float w = static_cast<float>(g_vignette.dots.width), h = static_cast<float>(g_vignette.dots.height);
        q[n++] = {g_vignette.view, s, r.offset.x / w, r.offset.y / h, (r.offset.x + r.extent.width) / w, (r.offset.y + r.extent.height) / h};
    }
    if (menu && Paint(device))
        n += Gather(q + n);
    D3D11_TEXTURE2D_DESC d;
    back->GetDesc(&d);
    const float half = d.Width * 0.5f;
    quaddraw::Eye eyes[2];
    for (int e = 0; e < 2; ++e) {
        const XrFovf& f = e ? right : left;
        eyes[e] = {V(g_eyes[e].position), Q(g_eyes[e].orientation), std::tan(f.angleLeft), std::tan(f.angleRight), std::tan(f.angleUp), std::tan(f.angleDown),
                   {e * half, 0.0f, half, static_cast<float>(d.Height), 0.0f, 1.0f}};
    }
    quaddraw::Draw(device, back, eyes, 2, q, n);
}

int Layers(XrSession session, XrSpace room, XrSpace head, ID3D11Device* device, int64_t format, const XrCompositionLayerQuad* screen,
           const XrCompositionLayerBaseHeader** list, int most) {
    // For the next frame's draws: a menu up and shown per eye.
    g_unshown = most >= 5 ? 0 : std::min(g_unshown + 1, 1000);
    g_ranAt = GetTickCount();
    const bool up = g_menuWas && !g_stand.gaveUp;
    const int taken = g_taken;
    g_taken = 0;
    g_taking = up && !screen && !g_takeBroken && most >= 0 && g_unshown < 18;  // (nobody given the frames: the menu as it was, on the monitor)
    if (!up) {
        if (g_menu)
            DropMenu();  // (its memory back: the window's size)
        const int step = vignette::StepOf(g_dark);
        if (!step || most < 1 || screen || !PaintVignette(device) || !PutDots(session, device, g_vignette))
            return 0;
        const XrRect2Di part = VignettePart(step);
        list[0] = Quad(g_vignette, head, VignetteSheet(), true, &part);
        return 1;
    }
    if (most < 5)
        return 0;
    if (screen) {
        DropMenu();
        const XrExtent2Di size = screen->subImage.imageRect.extent;
        Place(screen, size.width, size.height);
    }
    if (!g_haveGame || !Paint(device))
        return 0;
    int n = 0;
    if (!g_flat) {
        if (!g_menu || !Chain(session, g_menuShown, format, g_part.width, g_part.height)) {
            g_takeBroken = g_takeBroken || g_menuShown.broken;
            g_taking = g_taking && !g_takeBroken;
            g_haveGame = g_havePanel = g_haveGame && !g_takeBroken;
            return 0;
        }
        if (taken)
            g_menuShown.put = Put(device, g_menuShown, [&](ID3D11DeviceContext* c, ID3D11Texture2D* to) {
                const D3D11_BOX box{static_cast<UINT>(g_part.x), static_cast<UINT>(g_part.y), 0, static_cast<UINT>(g_part.x + g_part.width),
                                    static_cast<UINT>(g_part.y + g_part.height), 1};
                c->CopySubresourceRegion(to, 0, 0, 0, 0, g_menu, 0, &box);
            });
        if (g_menuShown.put)
            list[n++] = Quad(g_menuShown, room, g_game, false);
    }
    if (g_panelOn.load(std::memory_order_relaxed) && PutDots(session, device, g_panelShown))
        list[n++] = Quad(g_panelShown, room, g_panelSheet, true);
    Sheet beam, dot;
    bool on = false;
    if (LineNow(beam, dot, on)) {
        if (PutDots(session, device, g_beam))
            list[n++] = Quad(g_beam, room, beam, true);
        if (on && PutDots(session, device, g_dot))
            list[n++] = Quad(g_dot, room, dot, true);
    }
    if (Sheet wand; WandNow(wand) && PutDots(session, device, g_wand))
        list[n++] = Quad(g_wand, room, wand, true);
    return n;
}

void Window(ID3D11Device* device, ID3D11Texture2D* back) {
    if (!(g_menuWas && g_haveGame && !g_flat && g_menuFrom && Taking())) {
        window::ShowPart(0, 0, 0, 0);
        return;
    }
    // The piece round the menu in the window's own shape, where the mouse finds the rows too; the window not fitted: the whole picture where it is.
    float shape = 0.0f;
    constexpr float kShape = static_cast<float>(menumap::kShownWidth) / menumap::kShownHeight;
    menumap::Rect part{0, 0, g_wide, g_tall};
    if (window::FittedShape(shape))
        part = menumap::Middle(g_wide, g_tall, static_cast<int>(std::lround(menumap::kShownHeight * std::max(shape, kShape))),
                               static_cast<int>(std::lround(menumap::kShownWidth / std::min(shape, kShape))));
    window::ShowPart(part.x, part.y, part.width, part.height);
    const float w = static_cast<float>(g_wide), h = static_cast<float>(g_tall);
    quaddraw::Flat(device, back, g_menuFrom, part.x / w, part.y / h, (part.x + part.width) / w, (part.y + part.height) / h);
}

void RoomMoved() {
    g_place = true;
    g_haveEyes = false;
}
bool TakeRecenter() {
    if (g_recenterAt <= 0.0 || Ms() < g_recenterAt)
        return false;
    g_recenterAt = 0.0;
    g_pressed = vrpanel::kRecenter, g_pressedAt = Ms(), g_repaint = true;
    return true;
}

void Drop() {
    for (Shown* s : {&g_menuShown, &g_panelShown, &g_beam, &g_dot, &g_wand, &g_vignette}) {
        s->chain = XR_NULL_HANDLE;  // (the session's own: gone with it)
        s->images.clear();
        s->put = s->broken = false;
    }
    g_format = 0;
    g_haveEyes = g_taking = g_takeBroken = false;
    g_taken = 0;
    g_unshown = 1000;
    g_recenterAt = 0.0;
    g_vibrationTold = -1.0f;
    window::ShowPart(0, 0, 0, 0);
}

}  // namespace vrmenu
