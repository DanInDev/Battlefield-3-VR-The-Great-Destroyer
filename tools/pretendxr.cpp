// A pretend headset, for tests with no real one about (asleep, flat, or away): an OpenXR runtime of our own in one 32-bit DLL, answering the calls
// the mod makes as the Steam Frame lying at rest would. Nothing of SteamVR runs, nothing on the PC is changed: the game takes it only when
// build\runtime.txt says "pretend" (written within 20 minutes before its start, src/xr_runtime.cpp PreferSteamVr) and pretendxr.json lies beside the mod.
// Never in a release.
//
// Why: the Steam Frame switches itself off after an hour of rest (2026-12-16, 21:22:12). SteamVR then waits 300 ms for it at every picture, and a film
// that had run at 70 frames a second went on at 7.
//
// With tools/pretendxr.h's shared memory a test's program also plays the pretend player: the headset worn, the head and both controllers where it says,
// their grips, triggers, sticks and buttons. The controllers are the Steam Frame's (/interaction_profiles/valve/frame_controller), or any other's by a word
// of the environment, with paths it refuses, a saved binding that leaves some out and a motor that drops short pulses (tools/pretendxr.h).

#include <windows.h>

#include <d3d11.h>
#include <dxgi.h>

#define XR_USE_GRAPHICS_API_D3D11
#define XR_USE_PLATFORM_WIN32
#include <openxr/openxr.h>
#include <openxr/openxr_loader_negotiation.h>
#include <openxr/openxr_platform.h>
#include <openxr/openxr_reflection.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

#include "pretendxr.h"

namespace {

using pretendxr::Block;

constexpr const char* kProfile = "/interaction_profiles/valve/frame_controller";
constexpr const char* kProfileExtension = "XR_VALVE_frame_controller_interaction";
// The Steam Frame's own eyes, as the owner's logs have them (degrees: left, right, up, down), and how far apart.
constexpr float kFov[2][4] = {{-59.3f, 50.1f, 49.1f, -60.4f}, {-50.4f, 59.1f, 49.9f, -59.6f}};
constexpr float kEyesApart = 0.064f;
constexpr uint32_t kEyeSize = 2480;  // what SteamVR recommends for it
constexpr float kStanding = 1.6f;    // the floor below LOCAL's origin

std::recursive_mutex g_lock;

// ---- poses ----
XrQuaternionf Mul(const XrQuaternionf& a, const XrQuaternionf& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
XrVector3f Turn(const XrQuaternionf& q, const XrVector3f& v) {
    const XrVector3f t{2 * (q.y * v.z - q.z * v.y), 2 * (q.z * v.x - q.x * v.z), 2 * (q.x * v.y - q.y * v.x)};
    return {v.x + q.w * t.x + q.y * t.z - q.z * t.y, v.y + q.w * t.y + q.z * t.x - q.x * t.z, v.z + q.w * t.z + q.x * t.y - q.y * t.x};
}
XrPosef Mul(const XrPosef& a, const XrPosef& b) {
    const XrVector3f p = Turn(a.orientation, b.position);
    return {Mul(a.orientation, b.orientation), {a.position.x + p.x, a.position.y + p.y, a.position.z + p.z}};
}
XrPosef Inverse(const XrPosef& a) {
    const XrQuaternionf q{-a.orientation.x, -a.orientation.y, -a.orientation.z, a.orientation.w};
    const XrVector3f p = Turn(q, a.position);
    return {q, {-p.x, -p.y, -p.z}};
}
XrPosef From(const pretendxr::Pose& p) {
    XrQuaternionf q{p.turn[0], p.turn[1], p.turn[2], p.turn[3]};
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (!(n > 1e-4f))
        q = {0, 0, 0, 1};
    else
        q = {q.x / n, q.y / n, q.z / n, q.w / n};
    return {q, {p.place[0], p.place[1], p.place[2]}};
}

// ---- what the pretend player does ----
// The environment's words (pretendxr.h), as they were when the instance was made.
struct Choices {
    std::string profile = kProfile, runtime = "Pretend headset (the mod's own test runtime, tools/pretendxr.cpp)";
    std::vector<std::string> refuse, unbound;
    bool silent = false;
    float least = 0.0f;  // seconds
} g_choices;
std::string Word(const wchar_t* name) {
    wchar_t text[2048] = L"";
    const DWORD n = GetEnvironmentVariableW(name, text, 2048);
    std::string out;
    for (DWORD i = 0; i < n && n < 2048; ++i)
        out += static_cast<char>(text[i]);
    return out;
}
std::vector<std::string> Paths(const wchar_t* name) {
    std::vector<std::string> out;
    std::string one;
    for (const char c : Word(name) + ";") {
        if (c != ';')
            one += c;
        else if (!one.empty())
            out.push_back(std::move(one)), one.clear();
    }
    return out;
}
bool Among(const std::vector<std::string>& list, const std::string& path) {
    for (const std::string& s : list)
        if (s == path)
            return true;
    return false;
}
void ReadChoices() {
    g_choices = Choices{};
    if (const std::string p = Word(pretendxr::kProfileWord); !p.empty())
        g_choices.profile = p;
    if (const std::string r = Word(pretendxr::kRuntimeWord); !r.empty())
        g_choices.runtime = r;
    g_choices.refuse = Paths(pretendxr::kRefuseWord);
    g_choices.unbound = Paths(pretendxr::kUnboundWord);
    g_choices.silent = Word(pretendxr::kSilentWord) == "1";
    g_choices.least = static_cast<float>(std::atof(Word(pretendxr::kLeastWord).c_str())) / 1000.0f;
}

Block* g_block = nullptr;  // the shared memory (null: none could be made; the headset then lies asleep)
pretendxr::Pulses* g_pulses = nullptr;
Block g_now{};             // as last read (a frame's, at xrSyncActions and xrWaitFrame)
Block g_was{};             // the sync before

void Defaults(Block& b) {
    std::memset(&b, 0, sizeof(b));
    b.magic = pretendxr::kMagic;
    b.size = sizeof(Block);
    b.state = XR_SESSION_STATE_SYNCHRONIZED;
    b.hz = 72.0f;
    b.head.turn[3] = 1.0f;
    for (int i = 0; i < 2; ++i)
        b.grip[i].turn[3] = b.aim[i].turn[3] = 1.0f;
}

void OpenBlock() {
    if (g_block)
        return;
    Defaults(g_now);
    g_was = g_now;
    wchar_t own[128];
    const DWORD length = GetEnvironmentVariableW(pretendxr::kNameWord, own, 128);
    HANDLE map = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Block), length && length < 128 ? own : pretendxr::kName);
    if (!map)
        return;
    const bool there = GetLastError() == ERROR_ALREADY_EXISTS;
    g_block = static_cast<Block*>(MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Block)));
    std::wstring pulses = length && length < 128 ? own : pretendxr::kName;
    pulses += L"_pulses";
    if (HANDLE second = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(pretendxr::Pulses), pulses.c_str()))
        g_pulses = static_cast<pretendxr::Pulses*>(MapViewOfFile(second, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(pretendxr::Pulses)));
    if (g_block && (!there || g_block->magic != pretendxr::kMagic || g_block->size != sizeof(Block)))
        Defaults(*g_block);
    // (The handle is kept for the process's life.)
}

void ReadBlock() {
    OpenBlock();
    if (!g_block || g_block->magic != pretendxr::kMagic || g_block->size != sizeof(Block))
        return;
    Block b;
    for (int i = 0; i < 50; ++i) {
        const int32_t before = g_block->turn;
        MemoryBarrier();
        std::memcpy(&b, g_block, sizeof(b));
        MemoryBarrier();
        if (!(before & 1) && before == g_block->turn) {
            g_now = b;
            return;
        }
        YieldProcessor();
    }
    // (Being written for too long: what was read before stands.)
}

// ---- time ----
int64_t Now() {
    static LARGE_INTEGER frequency{};
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart / frequency.QuadPart * 1000000000LL + t.QuadPart % frequency.QuadPart * 1000000000LL / frequency.QuadPart;
}
void WaitUntil(int64_t when) {
    static HANDLE timer = [] {
        HANDLE t = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
        return t ? t : CreateWaitableTimerW(nullptr, FALSE, nullptr);
    }();
    for (int64_t left = when - Now(); left > 0; left = when - Now()) {
        if (left > 700000 && timer) {
            LARGE_INTEGER due;
            due.QuadPart = -(left - 500000) / 100;
            if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
                WaitForSingleObject(timer, 100);
        } else {
            YieldProcessor();
        }
    }
}

// ---- objects ----
struct Binding {
    std::string path;
    int hand;         // 0 left, 1 right
    std::string end;  // after "/input/": "trigger/value"
};
struct Action {
    XrActionType type;
    std::vector<Binding> bindings;
};
struct Space {
    enum Kind { kView, kLocal, kStage, kGrip, kAim, kNothing } kind;
    int hand;
    XrPosef offset;
};
struct Swapchain {
    ID3D11Texture2D* images[3] = {};
    uint32_t next = 0;
};

std::vector<std::string> g_paths;  // an XrPath is its place here, plus one
ID3D11Device* g_device = nullptr;
bool g_running = false;
XrSessionState g_state = XR_SESSION_STATE_UNKNOWN;
std::deque<XrSessionState> g_events;

XrPath PathOf(const std::string& s) {
    for (size_t i = 0; i < g_paths.size(); ++i)
        if (g_paths[i] == s)
            return i + 1;
    g_paths.push_back(s);
    return g_paths.size();
}
std::string TextOf(XrPath p) { return p >= 1 && p <= g_paths.size() ? g_paths[static_cast<size_t>(p) - 1] : std::string(); }
int HandOf(const std::string& path) { return path.rfind("/user/hand/left", 0) == 0 ? 0 : path.rfind("/user/hand/right", 0) == 0 ? 1 : -1; }

template <class T, class H>
T* Object(H handle) {
    return reinterpret_cast<T*>(static_cast<uintptr_t>(handle));
}
template <class H, class T>
H Handle(T* object) {
    return static_cast<H>(reinterpret_cast<uintptr_t>(object));
}

void To(XrSessionState s) {
    g_state = s;
    g_events.push_back(s);
    if (g_block)
        g_block->stateNow = s;
}
// The session a step at a time to the state asked for, once it runs.
void Follow() {
    if (!g_running || g_state == XR_SESSION_STATE_LOSS_PENDING)
        return;
    if (g_now.state == XR_SESSION_STATE_LOSS_PENDING) {
        To(XR_SESSION_STATE_LOSS_PENDING);
        return;
    }
    const int want = g_now.state < 3 ? 3 : g_now.state > 5 ? 5 : g_now.state;
    while (static_cast<int>(g_state) < want)
        To(static_cast<XrSessionState>(g_state + 1));
    while (static_cast<int>(g_state) > want)
        To(static_cast<XrSessionState>(g_state - 1));
}

// ---- an input's value: x (and y of a stick) ----
bool Value(const Block& b, const Binding& n, float& x, float& y) {
    if (n.hand < 0 || !b.tracked[n.hand])
        return false;
    const int h = n.hand;
    const uint32_t d = b.buttons[h];
    x = y = 0.0f;
    const std::string& e = n.end;
    const auto bit = [&](uint32_t which) { x = (d & which) ? 1.0f : 0.0f; };
    if (e == "squeeze/value" || e == "squeeze/force" || e == "squeeze")
        x = b.squeeze[h];
    else if (e == "squeeze/click")
        x = b.squeeze[h] > 0.7f ? 1.0f : 0.0f;
    else if (e == "trigger/value" || e == "trigger")
        x = b.trigger[h];
    else if (e == "trigger/click")
        x = b.trigger[h] > 0.9f ? 1.0f : 0.0f;
    else if (e == "thumbstick")
        x = b.stick[h][0], y = b.stick[h][1];
    else if (e == "thumbstick/x")
        x = b.stick[h][0];
    else if (e == "thumbstick/y")
        x = b.stick[h][1];
    else if (e == "thumbstick/click")
        bit(pretendxr::kStickClick);
    else if (e == "thumbstick/touch")
        bit(pretendxr::kStickTouch | pretendxr::kStickClick);
    else if (e == "a/click")
        bit(pretendxr::kA);
    else if (e == "b/click")
        bit(pretendxr::kB);
    else if (e == "x/click")
        bit(pretendxr::kX);
    else if (e == "y/click")
        bit(pretendxr::kY);
    else if (e == "menu/click")
        bit(pretendxr::kMenu);
    else if (e == "view/click")
        bit(pretendxr::kView);
    else if (e == "dpad_up/click")
        bit(pretendxr::kDpadUp);
    else if (e == "dpad_down/click")
        bit(pretendxr::kDpadDown);
    else if (e == "dpad_left/click")
        bit(pretendxr::kDpadLeft);
    else if (e == "dpad_right/click")
        bit(pretendxr::kDpadRight);
    return true;
}
// An action's value over its bindings (the greatest, as the specification has it), of the hand asked for (-1: either).
bool Value(const Block& b, const Action& a, int hand, float& x, float& y) {
    bool any = false;
    x = y = 0.0f;
    if (g_state != XR_SESSION_STATE_FOCUSED)
        return false;
    for (const Binding& n : a.bindings) {
        if (hand >= 0 && n.hand != hand)
            continue;
        float vx = 0, vy = 0;
        if (!Value(b, n, vx, vy))
            continue;
        if (!any || vx * vx + vy * vy > x * x + y * y)
            x = vx, y = vy;
        any = true;
    }
    return any;
}

// ---- the calls ----
XrResult XRAPI_CALL EnumerateApiLayerProperties(uint32_t, uint32_t* count, XrApiLayerProperties*) {
    *count = 0;
    return XR_SUCCESS;
}
const char* const kExtensions[] = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME, kProfileExtension, "XR_EXT_hp_mixed_reality_controller",
                                   "XR_HTC_vive_cosmos_controller_interaction", "XR_HTC_vive_focus3_controller_interaction",
                                   "XR_BD_controller_interaction"};
XrResult XRAPI_CALL EnumerateInstanceExtensionProperties(const char* layer, uint32_t capacity, uint32_t* count, XrExtensionProperties* out) {
    if (layer)
        return XR_ERROR_API_LAYER_NOT_PRESENT;
    const uint32_t n = static_cast<uint32_t>(std::size(kExtensions));
    *count = n;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < n)
        return XR_ERROR_SIZE_INSUFFICIENT;
    for (uint32_t i = 0; i < n; ++i) {
        strcpy_s(out[i].extensionName, kExtensions[i]);
        out[i].extensionVersion = 1;
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL CreateInstance(const XrInstanceCreateInfo* info, XrInstance* out) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    for (uint32_t i = 0; i < info->enabledExtensionCount; ++i) {
        bool have = false;
        for (const char* e : kExtensions)
            have = have || !std::strcmp(e, info->enabledExtensionNames[i]);
        if (!have)
            return XR_ERROR_EXTENSION_NOT_PRESENT;
    }
    ReadChoices();
    OpenBlock();
    *out = 1;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroyInstance(XrInstance) { return XR_SUCCESS; }
XrResult XRAPI_CALL GetInstanceProperties(XrInstance, XrInstanceProperties* p) {
    strcpy_s(p->runtimeName, g_choices.runtime.substr(0, XR_MAX_RUNTIME_NAME_SIZE - 1).c_str());
    p->runtimeVersion = XR_MAKE_VERSION(1, 0, 0);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL PollEvent(XrInstance, XrEventDataBuffer* e) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    ReadBlock();
    Follow();
    if (g_events.empty())
        return XR_EVENT_UNAVAILABLE;
    auto* changed = reinterpret_cast<XrEventDataSessionStateChanged*>(e);
    changed->type = XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED;
    changed->next = nullptr;
    changed->session = 1;
    changed->state = g_events.front();
    changed->time = Now();
    g_events.pop_front();
    return XR_SUCCESS;
}
XrResult XRAPI_CALL ResultToString(XrInstance, XrResult value, char buffer[XR_MAX_RESULT_STRING_SIZE]) {
    switch (value) {
#define PRETEND_CASE(name, number) \
    case name:                     \
        strcpy_s(buffer, XR_MAX_RESULT_STRING_SIZE, #name); \
        break;
        XR_LIST_ENUM_XrResult(PRETEND_CASE)
#undef PRETEND_CASE
    default:
        _snprintf_s(buffer, XR_MAX_RESULT_STRING_SIZE, _TRUNCATE, "XR_UNKNOWN_RESULT_%d", static_cast<int>(value));
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL StructureTypeToString(XrInstance, XrStructureType value, char buffer[XR_MAX_STRUCTURE_NAME_SIZE]) {
    _snprintf_s(buffer, XR_MAX_STRUCTURE_NAME_SIZE, _TRUNCATE, "XR_STRUCTURE_TYPE_%d", static_cast<int>(value));
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetSystem(XrInstance, const XrSystemGetInfo* info, XrSystemId* out) {
    if (info->formFactor != XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY)
        return XR_ERROR_FORM_FACTOR_UNSUPPORTED;
    *out = 1;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetSystemProperties(XrInstance, XrSystemId, XrSystemProperties* p) {
    p->systemId = 1;
    p->vendorId = 0;
    strcpy_s(p->systemName, "a pretend Steam Frame");
    p->graphicsProperties = {16384, 16384, 16};
    p->trackingProperties = {XR_TRUE, XR_TRUE};
    return XR_SUCCESS;
}
XrResult XRAPI_CALL EnumerateEnvironmentBlendModes(XrInstance, XrSystemId, XrViewConfigurationType, uint32_t capacity, uint32_t* count, XrEnvironmentBlendMode* out) {
    *count = 1;
    if (capacity)
        out[0] = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL EnumerateViewConfigurations(XrInstance, XrSystemId, uint32_t capacity, uint32_t* count, XrViewConfigurationType* out) {
    *count = 1;
    if (capacity)
        out[0] = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetViewConfigurationProperties(XrInstance, XrSystemId, XrViewConfigurationType type, XrViewConfigurationProperties* p) {
    p->viewConfigurationType = type;
    p->fovMutable = XR_TRUE;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL EnumerateViewConfigurationViews(XrInstance, XrSystemId, XrViewConfigurationType, uint32_t capacity, uint32_t* count, XrViewConfigurationView* out) {
    *count = 2;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < 2)
        return XR_ERROR_SIZE_INSUFFICIENT;
    for (int i = 0; i < 2; ++i) {
        out[i].recommendedImageRectWidth = out[i].recommendedImageRectHeight = kEyeSize;
        out[i].maxImageRectWidth = out[i].maxImageRectHeight = 8192;
        out[i].recommendedSwapchainSampleCount = 1;
        out[i].maxSwapchainSampleCount = 8;
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetD3D11GraphicsRequirementsKHR(XrInstance, XrSystemId, XrGraphicsRequirementsD3D11KHR* r) {
    // (The PC's graphics card with the most memory of its own: the game's.)
    IDXGIFactory1* factory = nullptr;
    r->minFeatureLevel = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
        return XR_ERROR_RUNTIME_FAILURE;
    SIZE_T most = 0;
    IDXGIAdapter1* adapter = nullptr;
    bool found = false;
    for (UINT i = 0; factory->EnumAdapters1(i, &adapter) == S_OK; ++i) {
        DXGI_ADAPTER_DESC1 d{};
        adapter->GetDesc1(&d);
        if (!(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && (!found || d.DedicatedVideoMemory > most)) {
            most = d.DedicatedVideoMemory;
            r->adapterLuid = d.AdapterLuid;
            found = true;
        }
        adapter->Release();
    }
    factory->Release();
    return found ? XR_SUCCESS : XR_ERROR_RUNTIME_FAILURE;
}
XrResult XRAPI_CALL CreateSession(XrInstance, const XrSessionCreateInfo* info, XrSession* out) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    for (auto* n = static_cast<const XrBaseInStructure*>(info->next); n; n = n->next)
        if (n->type == XR_TYPE_GRAPHICS_BINDING_D3D11_KHR) {
            ID3D11Device* device = reinterpret_cast<const XrGraphicsBindingD3D11KHR*>(n)->device;
            if (device)
                device->AddRef();
            if (g_device)
                g_device->Release();
            g_device = device;
        }
    if (!g_device)
        return XR_ERROR_GRAPHICS_DEVICE_INVALID;
    if (g_block)
        g_block->frames = 0;
    g_running = false;
    g_events.clear();
    *out = 1;
    To(XR_SESSION_STATE_IDLE);
    To(XR_SESSION_STATE_READY);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroySession(XrSession) {
    g_running = false;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL BeginSession(XrSession, const XrSessionBeginInfo*) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    g_running = true;
    To(XR_SESSION_STATE_SYNCHRONIZED);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL EndSession(XrSession) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    g_running = false;
    To(XR_SESSION_STATE_IDLE);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL RequestExitSession(XrSession) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    To(XR_SESSION_STATE_STOPPING);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL EnumerateReferenceSpaces(XrSession, uint32_t capacity, uint32_t* count, XrReferenceSpaceType* out) {
    *count = 3;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < 3)
        return XR_ERROR_SIZE_INSUFFICIENT;
    out[0] = XR_REFERENCE_SPACE_TYPE_VIEW, out[1] = XR_REFERENCE_SPACE_TYPE_LOCAL, out[2] = XR_REFERENCE_SPACE_TYPE_STAGE;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetReferenceSpaceBoundsRect(XrSession, XrReferenceSpaceType, XrExtent2Df* bounds) {
    *bounds = {0, 0};
    return XR_SPACE_BOUNDS_UNAVAILABLE;
}
XrResult XRAPI_CALL CreateReferenceSpace(XrSession, const XrReferenceSpaceCreateInfo* info, XrSpace* out) {
    auto* s = new Space{};
    s->kind = info->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_VIEW    ? Space::kView
              : info->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_STAGE ? Space::kStage
                                                                          : Space::kLocal;
    s->offset = info->poseInReferenceSpace;
    *out = Handle<XrSpace>(s);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL CreateActionSpace(XrSession, const XrActionSpaceCreateInfo* info, XrSpace* out) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    auto* s = new Space{};
    s->kind = Space::kNothing;
    s->offset = info->poseInActionSpace;
    const int hand = info->subactionPath ? HandOf(TextOf(info->subactionPath)) : -1;
    for (const Binding& n : Object<Action>(info->action)->bindings)
        if (hand < 0 || n.hand == hand) {
            s->kind = n.end == "grip/pose" ? Space::kGrip : n.end == "aim/pose" ? Space::kAim : Space::kNothing;
            s->hand = n.hand;
            if (s->kind != Space::kNothing)
                break;
        }
    *out = Handle<XrSpace>(s);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroySpace(XrSpace space) {
    delete Object<Space>(space);
    return XR_SUCCESS;
}
// A space's place in LOCAL; false when it isn't there now (a controller not tracked, or nobody wearing the headset).
bool PlaceOf(const Space& s, XrPosef& out) {
    XrPosef at{{0, 0, 0, 1}, {0, 0, 0}};
    switch (s.kind) {
    case Space::kView:
        at = From(g_now.head);
        break;
    case Space::kLocal:
        break;
    case Space::kStage:
        at.position.y = -kStanding;
        break;
    case Space::kGrip:
    case Space::kAim:
        if (g_state != XR_SESSION_STATE_FOCUSED || !g_now.tracked[s.hand])
            return false;
        at = From(s.kind == Space::kGrip ? g_now.grip[s.hand] : g_now.aim[s.hand]);
        break;
    default:
        return false;
    }
    out = Mul(at, s.offset);
    return true;
}
XrResult XRAPI_CALL LocateSpace(XrSpace space, XrSpace base, XrTime, XrSpaceLocation* l) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    const Space &s = *Object<Space>(space), &b = *Object<Space>(base);
    XrPosef there, from;
    l->locationFlags = 0;
    l->pose = {{0, 0, 0, 1}, {0, 0, 0}};
    XrSpaceVelocity* v = nullptr;
    for (auto* n = static_cast<XrBaseOutStructure*>(l->next); n; n = n->next)
        if (n->type == XR_TYPE_SPACE_VELOCITY)
            v = reinterpret_cast<XrSpaceVelocity*>(n);
    if (v) {
        v->velocityFlags = 0;
        v->linearVelocity = v->angularVelocity = {0, 0, 0};
    }
    if (!PlaceOf(s, there) || !PlaceOf(b, from))
        return XR_SUCCESS;
    l->pose = Mul(Inverse(from), there);
    l->locationFlags = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT |
                       XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
    if (v) {
        v->velocityFlags = XR_SPACE_VELOCITY_LINEAR_VALID_BIT | XR_SPACE_VELOCITY_ANGULAR_VALID_BIT;
        if (s.kind == Space::kGrip || s.kind == Space::kAim) {
            const XrQuaternionf in = Inverse(from).orientation;
            const float* a = g_now.linear[s.hand];
            const float* w = g_now.angular[s.hand];
            v->linearVelocity = Turn(in, {a[0], a[1], a[2]});
            v->angularVelocity = Turn(in, {w[0], w[1], w[2]});
        }
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL LocateViews(XrSession, const XrViewLocateInfo* info, XrViewState* state, uint32_t capacity, uint32_t* count, XrView* views) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    *count = 2;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < 2)
        return XR_ERROR_SIZE_INSUFFICIENT;
    XrPosef from;
    if (!PlaceOf(*Object<Space>(info->space), from)) {
        state->viewStateFlags = 0;
        return XR_SUCCESS;
    }
    state->viewStateFlags = XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_TRACKED_BIT |
                            XR_VIEW_STATE_POSITION_TRACKED_BIT;
    const XrPosef head = Mul(Inverse(from), From(g_now.head));
    for (int e = 0; e < 2; ++e) {
        const XrPosef eye{{0, 0, 0, 1}, {(e ? 0.5f : -0.5f) * kEyesApart, 0, 0}};
        views[e].pose = Mul(head, eye);
        constexpr float kRad = 3.14159265f / 180.0f;
        views[e].fov = {kFov[e][0] * kRad, kFov[e][1] * kRad, kFov[e][2] * kRad, kFov[e][3] * kRad};
    }
    return XR_SUCCESS;
}

// ---- the picture's textures ----
XrResult XRAPI_CALL EnumerateSwapchainFormats(XrSession, uint32_t capacity, uint32_t* count, int64_t* out) {
    static const int64_t formats[] = {DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB, DXGI_FORMAT_R8G8B8A8_UNORM,
                                      DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_R16G16B16A16_FLOAT};
    *count = static_cast<uint32_t>(std::size(formats));
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < *count)
        return XR_ERROR_SIZE_INSUFFICIENT;
    std::memcpy(out, formats, sizeof(formats));
    return XR_SUCCESS;
}
DXGI_FORMAT Typeless(int64_t f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
    case DXGI_FORMAT_R8G8B8A8_UNORM:
        return DXGI_FORMAT_R8G8B8A8_TYPELESS;
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8A8_UNORM:
        return DXGI_FORMAT_B8G8R8A8_TYPELESS;
    case DXGI_FORMAT_R16G16B16A16_FLOAT:
        return DXGI_FORMAT_R16G16B16A16_TYPELESS;
    default:
        return DXGI_FORMAT_UNKNOWN;
    }
}
XrResult XRAPI_CALL CreateSwapchain(XrSession, const XrSwapchainCreateInfo* info, XrSwapchain* out) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    D3D11_TEXTURE2D_DESC d{};
    d.Width = info->width;
    d.Height = info->height;
    d.MipLevels = info->mipCount;
    d.ArraySize = info->arraySize;
    d.Format = Typeless(info->format);
    d.SampleDesc.Count = info->sampleCount;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (d.Format == DXGI_FORMAT_UNKNOWN || !g_device)
        return XR_ERROR_SWAPCHAIN_FORMAT_UNSUPPORTED;
    auto* s = new Swapchain{};
    for (ID3D11Texture2D*& image : s->images)
        if (FAILED(g_device->CreateTexture2D(&d, nullptr, &image))) {
            for (ID3D11Texture2D* made : s->images)
                if (made)
                    made->Release();
            delete s;
            return XR_ERROR_OUT_OF_MEMORY;
        }
    *out = Handle<XrSwapchain>(s);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroySwapchain(XrSwapchain chain) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    auto* s = Object<Swapchain>(chain);
    for (ID3D11Texture2D* image : s->images)
        image->Release();
    delete s;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL EnumerateSwapchainImages(XrSwapchain chain, uint32_t capacity, uint32_t* count, XrSwapchainImageBaseHeader* out) {
    *count = 3;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < 3)
        return XR_ERROR_SIZE_INSUFFICIENT;
    auto* images = reinterpret_cast<XrSwapchainImageD3D11KHR*>(out);
    for (int i = 0; i < 3; ++i)
        images[i].texture = Object<Swapchain>(chain)->images[i];
    return XR_SUCCESS;
}
XrResult XRAPI_CALL AcquireSwapchainImage(XrSwapchain chain, const XrSwapchainImageAcquireInfo*, uint32_t* index) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    auto* s = Object<Swapchain>(chain);
    *index = s->next;
    s->next = (s->next + 1) % 3;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL WaitSwapchainImage(XrSwapchain, const XrSwapchainImageWaitInfo*) { return XR_SUCCESS; }
XrResult XRAPI_CALL ReleaseSwapchainImage(XrSwapchain, const XrSwapchainImageReleaseInfo*) { return XR_SUCCESS; }

// ---- frames ----
XrResult XRAPI_CALL WaitFrame(XrSession, const XrFrameWaitInfo*, XrFrameState* f) {
    static int64_t s_last = 0;
    float hz;
    bool beats, seen;
    {
        std::lock_guard<std::recursive_mutex> hold(g_lock);
        ReadBlock();
        hz = g_now.hz >= 20.0f && g_now.hz <= 1000.0f ? g_now.hz : 72.0f;
        beats = g_now.beats != 0;
        seen = g_state == XR_SESSION_STATE_VISIBLE || g_state == XR_SESSION_STATE_FOCUSED;
    }
    const int64_t period = static_cast<int64_t>(1e9 / hz), now = Now();
    int64_t at = s_last + period;
    if (!s_last || now - s_last > 1000000000LL)
        at = now;
    else if (at < now)  // (late: at once, or with beats at the next one)
        at = beats ? at + ((now - at) / period + 1) * period : now;
    WaitUntil(at);
    s_last = at;
    f->predictedDisplayTime = at + 2 * period;
    f->predictedDisplayPeriod = period;
    f->shouldRender = seen ? XR_TRUE : XR_FALSE;
    if (g_block)
        g_block->displayTime = f->predictedDisplayTime;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL BeginFrame(XrSession, const XrFrameBeginInfo*) { return XR_SUCCESS; }
XrResult XRAPI_CALL EndFrame(XrSession, const XrFrameEndInfo*) {
    if (g_block)
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(&g_block->frames));
    return XR_SUCCESS;
}

// ---- the controllers ----
XrResult XRAPI_CALL StringToPath(XrInstance, const char* text, XrPath* out) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    if (!text || text[0] != '/')
        return XR_ERROR_PATH_FORMAT_INVALID;
    *out = PathOf(text);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL PathToString(XrInstance, XrPath path, uint32_t capacity, uint32_t* count, char* out) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    const std::string text = TextOf(path);
    if (text.empty())
        return XR_ERROR_PATH_INVALID;
    *count = static_cast<uint32_t>(text.size() + 1);
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < *count)
        return XR_ERROR_SIZE_INSUFFICIENT;
    strcpy_s(out, capacity, text.c_str());
    return XR_SUCCESS;
}
XrResult XRAPI_CALL CreateActionSet(XrInstance, const XrActionSetCreateInfo*, XrActionSet* out) {
    *out = 1;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroyActionSet(XrActionSet) { return XR_SUCCESS; }
XrResult XRAPI_CALL CreateAction(XrActionSet, const XrActionCreateInfo* info, XrAction* out) {
    *out = Handle<XrAction>(new Action{info->actionType, {}});
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroyAction(XrAction) { return XR_SUCCESS; }  // (kept: a space of it may still be asked for)
XrResult XRAPI_CALL SuggestInteractionProfileBindings(XrInstance, const XrInteractionProfileSuggestedBinding* s) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    if (Among(g_choices.refuse, TextOf(s->interactionProfile)))
        return XR_ERROR_PATH_UNSUPPORTED;
    for (uint32_t i = 0; i < s->countSuggestedBindings; ++i)
        if (Among(g_choices.refuse, TextOf(s->suggestedBindings[i].binding)))
            return XR_ERROR_PATH_UNSUPPORTED;
    if (TextOf(s->interactionProfile) != g_choices.profile)
        return XR_SUCCESS;  // (taken, for controllers that aren't there)
    for (uint32_t i = 0; i < s->countSuggestedBindings; ++i)
        Object<Action>(s->suggestedBindings[i].action)->bindings.clear();
    for (uint32_t i = 0; i < s->countSuggestedBindings; ++i) {
        const std::string path = TextOf(s->suggestedBindings[i].binding);
        if (Among(g_choices.unbound, path))
            continue;  // (the player's saved binding hasn't got it)
        const size_t in = path.find("/input/"), outAt = path.find("/output/");
        Object<Action>(s->suggestedBindings[i].action)
            ->bindings.push_back({path, HandOf(path), in != std::string::npos ? path.substr(in + 7) : outAt != std::string::npos ? path.substr(outAt + 1) : path});
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL AttachSessionActionSets(XrSession, const XrSessionActionSetsAttachInfo*) { return XR_SUCCESS; }
XrResult XRAPI_CALL GetCurrentInteractionProfile(XrSession, XrPath top, XrInteractionProfileState* p) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    const int hand = HandOf(TextOf(top));
    p->interactionProfile = hand >= 0 && g_now.tracked[hand] ? PathOf(g_choices.profile) : XR_NULL_PATH;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL SyncActions(XrSession, const XrActionsSyncInfo*) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    g_was = g_now;
    ReadBlock();
    return g_state == XR_SESSION_STATE_FOCUSED ? XR_SUCCESS : XR_SESSION_NOT_FOCUSED;
}
int HandAsked(const XrActionStateGetInfo* info) { return info->subactionPath ? HandOf(TextOf(info->subactionPath)) : -1; }
XrResult XRAPI_CALL GetActionStateBoolean(XrSession, const XrActionStateGetInfo* info, XrActionStateBoolean* s) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    float x, y, wx, wy;
    const Action& a = *Object<Action>(info->action);
    s->isActive = Value(g_now, a, HandAsked(info), x, y);
    Value(g_was, a, HandAsked(info), wx, wy);
    s->currentState = x > 0.5f;
    s->changedSinceLastSync = (x > 0.5f) != (wx > 0.5f);
    s->lastChangeTime = 0;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetActionStateFloat(XrSession, const XrActionStateGetInfo* info, XrActionStateFloat* s) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    float x, y, wx, wy;
    const Action& a = *Object<Action>(info->action);
    s->isActive = Value(g_now, a, HandAsked(info), x, y);
    Value(g_was, a, HandAsked(info), wx, wy);
    s->currentState = x;
    s->changedSinceLastSync = x != wx;
    s->lastChangeTime = 0;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetActionStateVector2f(XrSession, const XrActionStateGetInfo* info, XrActionStateVector2f* s) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    float x, y, wx, wy;
    const Action& a = *Object<Action>(info->action);
    s->isActive = Value(g_now, a, HandAsked(info), x, y);
    Value(g_was, a, HandAsked(info), wx, wy);
    s->currentState = {x, y};
    s->changedSinceLastSync = x != wx || y != wy;
    s->lastChangeTime = 0;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetActionStatePose(XrSession, const XrActionStateGetInfo* info, XrActionStatePose* s) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    float x, y;
    s->isActive = Value(g_now, *Object<Action>(info->action), HandAsked(info), x, y);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL EnumerateBoundSourcesForAction(XrSession, const XrBoundSourcesForActionEnumerateInfo* info, uint32_t capacity, uint32_t* count, XrPath* out) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    const Action& a = *Object<Action>(info->action);
    uint32_t n = 0;
    for (const Binding& b : a.bindings)
        if (b.hand >= 0 && g_now.tracked[b.hand] && !(g_choices.silent && a.type == XR_ACTION_TYPE_VIBRATION_OUTPUT)) {
            if (capacity && n < capacity)
                out[n] = PathOf(b.path);
            ++n;
        }
    *count = n;
    return capacity && capacity < n ? XR_ERROR_SIZE_INSUFFICIENT : XR_SUCCESS;
}
XrResult XRAPI_CALL ApplyHapticFeedback(XrSession, const XrHapticActionInfo* info, const XrHapticBaseHeader* what) {
    std::lock_guard<std::recursive_mutex> hold(g_lock);
    if (g_state != XR_SESSION_STATE_FOCUSED)
        return XR_SESSION_NOT_FOCUSED;
    for (const Binding& b : Object<Action>(info->action)->bindings)
        if (b.hand >= 0 && g_block) {
            ++g_block->buzzes[b.hand];
            if (what && what->type == XR_TYPE_HAPTIC_VIBRATION) {
                const auto& v = *reinterpret_cast<const XrHapticVibration*>(what);
                g_block->buzz[b.hand] = v.amplitude;
                if (g_pulses) {
                    const float seconds = static_cast<float>(v.duration) * 1e-9f;
                    g_pulses->pulse[g_pulses->count % pretendxr::kPulsesKept] = {b.hand, seconds, v.amplitude, v.frequency, Now(), seconds + 0.0005f >= g_choices.least};
                    InterlockedIncrement(reinterpret_cast<volatile LONG*>(&g_pulses->count));
                }
            }
        }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL StopHapticFeedback(XrSession, const XrHapticActionInfo*) { return XR_SUCCESS; }

XrResult XRAPI_CALL GetInstanceProcAddr(XrInstance, const char* name, PFN_xrVoidFunction* out) {
    *out = nullptr;
#define PRETEND_CALL(call)                                   \
    if (!std::strcmp(name, "xr" #call)) {                    \
        const PFN_xr##call typed = &call;                    \
        *out = reinterpret_cast<PFN_xrVoidFunction>(typed);  \
        return XR_SUCCESS;                                   \
    }
    if (!std::strcmp(name, "xrGetInstanceProcAddr")) {
        const PFN_xrGetInstanceProcAddr typed = &GetInstanceProcAddr;
        *out = reinterpret_cast<PFN_xrVoidFunction>(typed);
        return XR_SUCCESS;
    }
    PRETEND_CALL(EnumerateApiLayerProperties)
    PRETEND_CALL(EnumerateInstanceExtensionProperties)
    PRETEND_CALL(CreateInstance)
    PRETEND_CALL(DestroyInstance)
    PRETEND_CALL(GetInstanceProperties)
    PRETEND_CALL(PollEvent)
    PRETEND_CALL(ResultToString)
    PRETEND_CALL(StructureTypeToString)
    PRETEND_CALL(GetSystem)
    PRETEND_CALL(GetSystemProperties)
    PRETEND_CALL(EnumerateEnvironmentBlendModes)
    PRETEND_CALL(EnumerateViewConfigurations)
    PRETEND_CALL(GetViewConfigurationProperties)
    PRETEND_CALL(EnumerateViewConfigurationViews)
    PRETEND_CALL(GetD3D11GraphicsRequirementsKHR)
    PRETEND_CALL(CreateSession)
    PRETEND_CALL(DestroySession)
    PRETEND_CALL(BeginSession)
    PRETEND_CALL(EndSession)
    PRETEND_CALL(RequestExitSession)
    PRETEND_CALL(EnumerateReferenceSpaces)
    PRETEND_CALL(GetReferenceSpaceBoundsRect)
    PRETEND_CALL(CreateReferenceSpace)
    PRETEND_CALL(CreateActionSpace)
    PRETEND_CALL(DestroySpace)
    PRETEND_CALL(LocateSpace)
    PRETEND_CALL(LocateViews)
    PRETEND_CALL(EnumerateSwapchainFormats)
    PRETEND_CALL(CreateSwapchain)
    PRETEND_CALL(DestroySwapchain)
    PRETEND_CALL(EnumerateSwapchainImages)
    PRETEND_CALL(AcquireSwapchainImage)
    PRETEND_CALL(WaitSwapchainImage)
    PRETEND_CALL(ReleaseSwapchainImage)
    PRETEND_CALL(WaitFrame)
    PRETEND_CALL(BeginFrame)
    PRETEND_CALL(EndFrame)
    PRETEND_CALL(StringToPath)
    PRETEND_CALL(PathToString)
    PRETEND_CALL(CreateActionSet)
    PRETEND_CALL(DestroyActionSet)
    PRETEND_CALL(CreateAction)
    PRETEND_CALL(DestroyAction)
    PRETEND_CALL(SuggestInteractionProfileBindings)
    PRETEND_CALL(AttachSessionActionSets)
    PRETEND_CALL(GetCurrentInteractionProfile)
    PRETEND_CALL(SyncActions)
    PRETEND_CALL(GetActionStateBoolean)
    PRETEND_CALL(GetActionStateFloat)
    PRETEND_CALL(GetActionStateVector2f)
    PRETEND_CALL(GetActionStatePose)
    PRETEND_CALL(EnumerateBoundSourcesForAction)
    PRETEND_CALL(ApplyHapticFeedback)
    PRETEND_CALL(StopHapticFeedback)
#undef PRETEND_CALL
    return XR_ERROR_FUNCTION_UNSUPPORTED;
}

}  // namespace

// What the OpenXR loader asks of a runtime's library first. (Its plain name in the DLL's list: a 32-bit __stdcall function's own has an underscore and a
// count round it.)
#if defined(_M_IX86)
#pragma comment(linker, "/EXPORT:xrNegotiateLoaderRuntimeInterface=_xrNegotiateLoaderRuntimeInterface@8")
#else
#pragma comment(linker, "/EXPORT:xrNegotiateLoaderRuntimeInterface")
#endif
extern "C" XrResult XRAPI_CALL xrNegotiateLoaderRuntimeInterface(const XrNegotiateLoaderInfo* loader, XrNegotiateRuntimeRequest* request) {
    if (!loader || !request || loader->structType != XR_LOADER_INTERFACE_STRUCT_LOADER_INFO || request->structType != XR_LOADER_INTERFACE_STRUCT_RUNTIME_REQUEST ||
        loader->minInterfaceVersion > XR_CURRENT_LOADER_RUNTIME_VERSION || loader->maxInterfaceVersion < XR_CURRENT_LOADER_RUNTIME_VERSION)
        return XR_ERROR_INITIALIZATION_FAILED;
    request->runtimeInterfaceVersion = XR_CURRENT_LOADER_RUNTIME_VERSION;
    request->runtimeApiVersion = XR_MAKE_VERSION(1, 0, 34);
    request->getInstanceProcAddr = &GetInstanceProcAddr;
    return XR_SUCCESS;
}
