// A simulated headset with two controllers for the bench (issue #25): a small OpenXR runtime, loaded by the game's own OpenXR loader in SteamVR's
// place when XR_RUNTIME_JSON names simxr.json. The mod can't tell the difference, so everything behind a session runs with nobody in a headset:
// the hands following the controllers, squeezes, holsters, the buzz, the eyes' pictures as they're handed over. What it can't tell is how any of it
// feels or whether it reads well through lenses.
//
// Never shipped: no package names it, and only the bench (tools\together-bench.ps1 sim) points a game at it.
//
// Beside the DLL: simxr.txt, the script (simtrack.h's format), read again whenever it changes; simxr.log, what was done and when, with every buzz the
// mod asked for and a line a second on the frames; the pictures `save` asks for; netdelay.txt, how late the game's packets leave (netdelay.inl).
//
// It is strict where a real runtime is: calls out of order, controls the controller hasn't, a second acquire without a release are refused with
// OpenXR's own errors, and counted in the log.

#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D11
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <d3d11.h>
#include <dxgi.h>
#include <openxr/openxr.h>
#include <openxr/openxr_loader_negotiation.h>
#include <openxr/openxr_platform.h>

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <MinHook.h>

#include "simtrack.h"

namespace {

using simtrack::Pose;
using simtrack::Quat;
using simtrack::Vec;

constexpr double kHertz = 72.0;             // the Quest 3's over Steam Link
constexpr uint32_t kEyeWidth = 2064, kEyeHeight = 2208;
constexpr float kHalfIpd = 0.032f;
// A Quest 3's eye, degrees: the left one's outer, inner, up and down; the right one the mirror image.
constexpr float kOuter = 54.0f, kInner = 40.0f, kUp = 42.0f, kDown = 55.0f;
constexpr int kImages = 3;

// The palm (grip) from the aim, on a Touch controller, as the mod learned it from a real one (standin.txt's defaults): 60 degrees about the right, 3 cm
// down and 9.5 cm back.
const Pose kGripFromAim = {{0.5f, 0.0f, 0.0f, 0.8660254f}, {0.0f, -0.03f, 0.095f}};

std::recursive_mutex g_lock;
HMODULE g_self = nullptr;
FILE* g_log = nullptr;

std::wstring Beside(const std::wstring& name) {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(g_self, path, MAX_PATH);
    std::wstring file = path;
    file.resize(file.find_last_of(L'\\') + 1);
    return file + name;
}

XrTime Now() {
    static const LONGLONG frequency = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return f.QuadPart;
    }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return c.QuadPart / frequency * 1000000000LL + c.QuadPart % frequency * 1000000000LL / frequency;
}
double Seconds(XrTime t) {
    static const XrTime start = Now();
    return static_cast<double>(t - start) / 1e9;
}

void Say(const char* format, ...) {
    std::lock_guard hold(g_lock);
    if (!g_log)
        g_log = _wfsopen(Beside(L"simxr.log").c_str(), L"w", _SH_DENYWR);
    if (!g_log)
        return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(g_log, "[%02u:%02u:%02u.%03u] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list args;
    va_start(args, format);
    vfprintf(g_log, format, args);
    va_end(args);
    fputc('\n', g_log);
    fflush(g_log);
}

// ---- What the mod made ----

struct Space {
    enum Kind { kRoom, kStage, kView, kGrip, kAim } kind = kRoom;
    int side = 0;
    Pose offset;
};
struct Binding {
    XrPath path = XR_NULL_PATH;
    int side = 0;
    std::string control;  // after "input/": "trigger/value", "grip/pose"; "haptic" for the buzz
};
struct Action {
    XrActionType type = XR_ACTION_TYPE_BOOLEAN_INPUT;
    std::string name;
    std::vector<XrPath> subs;
    std::vector<Binding> bound;
    struct Read {
        float x = 0, y = 0;
        bool active = false, changed = false;
        XrTime since = 0;
    } read[3];  // any hand, the left, the right
};
struct Chain {
    std::vector<ID3D11Texture2D*> image;
    XrSwapchainCreateInfo info{};
    int next = 0, held = -1, last = -1;
    bool waited = false;
};
struct Session {
    ID3D11Device* device = nullptr;
    XrSessionState state = XR_SESSION_STATE_IDLE;
    bool running = false, attached = false;
    bool waited = false, begun = false;
    XrTime display = 0;
};

bool g_instance = false;
Session* g_session = nullptr;
std::vector<std::string> g_paths(1);  // (0: no path)
std::vector<Action*> g_actions;
bool g_profileTaken = false;
std::deque<XrEventDataBuffer> g_events;

simtrack::World g_world;
std::vector<simtrack::Step> g_steps;
bool g_buzzRefused = false;  // (a script's "buzz refused")
size_t g_nextStep = 0, g_nextMove = 0;  // (movements are laid down simtrack::kAhead before they begin)
double g_scriptFrom = 0;
bool g_scriptOn = false;
std::string g_saveAs;

// A second's count, and since the start the calls refused.
struct Counts {
    uint32_t frames = 0, shown = 0, projection = 0, quad = 0, empty = 0, buzz[2] = {};
    float lag = 0;  // the most an eye was turned away from where the head was at the picture's time, degrees
    double at = 0;
} g_counts;
uint32_t g_refused = 0;

XrResult Refuse(XrResult r, const char* why) {
    std::lock_guard hold(g_lock);
    if (++g_refused <= 50)
        Say("REFUSED %d: %s", static_cast<int>(r), why);
    return r;
}

template <class T, class H>
T* Of(H handle) {
#if XR_PTR_SIZE == 8
    return reinterpret_cast<T*>(handle);
#else
    return reinterpret_cast<T*>(static_cast<uintptr_t>(handle));
#endif
}
template <class H, class T>
H To(T* object) {
#if XR_PTR_SIZE == 8
    return reinterpret_cast<H>(object);
#else
    return static_cast<H>(reinterpret_cast<uintptr_t>(object));
#endif
}

Pose FromXr(const XrPosef& p) {
    return {{p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w}, {p.position.x, p.position.y, p.position.z}};
}
XrPosef ToXr(const Pose& p) { return {{p.q.x, p.q.y, p.q.z, p.q.w}, {p.p.x, p.p.y, p.p.z}}; }

void SetState(XrSessionState state) {
    if (!g_session || g_session->state == state)
        return;
    g_session->state = state;
    XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
    auto* change = reinterpret_cast<XrEventDataSessionStateChanged*>(&e);
    change->type = XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED;
    change->next = nullptr;
    change->session = To<XrSession>(g_session);
    change->state = state;
    change->time = Now();
    g_events.push_back(e);
    Say("session state %d", static_cast<int>(state));
}

// ---- The script ----

void ReadScript() {
    static FILETIME s_seen{};
    static ULONGLONG s_looked = 0;
    const ULONGLONG tick = GetTickCount64();
    if (tick - s_looked < 50)
        return;
    s_looked = tick;
    const std::wstring file = Beside(L"simxr.txt");
    WIN32_FILE_ATTRIBUTE_DATA info;
    if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &info) || CompareFileTime(&info.ftLastWriteTime, &s_seen) == 0)
        return;
    std::ifstream in(file, std::ios::binary);
    if (!in)
        return;  // (being written: the next look)
    s_seen = info.ftLastWriteTime;
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::vector<simtrack::Step> steps;
    std::string why;
    if (!simtrack::Parse(text, steps, why)) {
        Say("script NOT UNDERSTOOD, %s: nothing of it done", why.c_str());
        return;
    }
    g_steps = std::move(steps);
    g_nextStep = 0;
    g_scriptFrom = Seconds(Now());
    g_nextMove = 0;
    g_world.Cut(g_scriptFrom);
    g_scriptOn = true;
    Say("script started: %zu steps over %.2f s", g_steps.size(), simtrack::Length(g_steps));
}

void RunScript() {
    ReadScript();
    if (!g_scriptOn)
        return;
    const double now = Seconds(Now());
    for (; g_nextMove < g_steps.size() && g_scriptFrom + g_steps[g_nextMove].at <= now + simtrack::kAhead; ++g_nextMove)
        if (g_steps[g_nextMove].what == simtrack::Do::kPose)
            g_world.Apply(g_steps[g_nextMove], g_scriptFrom + g_steps[g_nextMove].at);
    while (g_nextStep < g_steps.size() && g_scriptFrom + g_steps[g_nextStep].at <= now) {
        const simtrack::Step& s = g_steps[g_nextStep++];
        if (s.what != simtrack::Do::kPose)
            g_world.Apply(s, g_scriptFrom + s.at);
        if (s.what == simtrack::Do::kSay)
            Say("say: %s", s.name.c_str());
        else if (s.what == simtrack::Do::kSave) {
            if (!g_saveAs.empty())
                Say("save %s LOST: %s asked for before it was handed over", g_saveAs.c_str(), s.name.c_str());
            g_saveAs = s.name;
        } else if (s.what == simtrack::Do::kRecenter && g_session) {
            XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
            auto* change = reinterpret_cast<XrEventDataReferenceSpaceChangePending*>(&e);
            change->type = XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING;
            change->next = nullptr;
            change->session = To<XrSession>(g_session);
            change->referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
            change->changeTime = Now();
            change->poseValid = XR_FALSE;
            change->poseInPreviousSpace = {{0, 0, 0, 1}, {0, 0, 0}};
            g_events.push_back(e);
            Say("recentered");
        } else if (s.what == simtrack::Do::kHeadset) {
            Say("headset %s", s.value > 0 ? "on" : "off");
        } else if (s.what == simtrack::Do::kBuzz) {
            g_buzzRefused = s.value > 0;
            Say("buzzes %s", g_buzzRefused ? "refused" : "taken");
        }
    }
    // (The picture asked for is part of the script: it isn't over until that is on the disk.)
    if (g_nextStep == g_steps.size() && now >= g_scriptFrom + simtrack::Length(g_steps) && g_saveAs.empty()) {
        g_scriptOn = false;
        Say("script done");
    }
}

// ---- Poses ----

Pose RoomPose(const Space& s, XrTime t) {
    const double at = Seconds(t);
    switch (s.kind) {
    case Space::kStage: return Pose{{}, {0, -1.6f, 0}} * s.offset;
    case Space::kView: return g_world.At(simtrack::kHead, at) * s.offset;
    case Space::kGrip:
    case Space::kAim: {
        // The script gives the aim's turn at the palm's place.
        const Pose hand = g_world.At(s.side, at);
        const Pose grip = {simtrack::Normalized(hand.q * kGripFromAim.q), hand.p};
        return (s.kind == Space::kGrip ? grip : grip * simtrack::Inverse(kGripFromAim)) * s.offset;
    }
    default: return s.offset;
    }
}

bool Here(const Space& s) {
    if (s.kind != Space::kGrip && s.kind != Space::kAim)
        return true;
    return g_world.Worn() && g_session && g_session->state == XR_SESSION_STATE_FOCUSED && g_world.Seen(s.side);
}

// ---- Paths and controls ----

XrPath PathOf(const std::string& text) {
    for (size_t i = 1; i < g_paths.size(); ++i)
        if (g_paths[i] == text)
            return static_cast<XrPath>(i);
    g_paths.push_back(text);
    return static_cast<XrPath>(g_paths.size() - 1);
}
const char* TextOf(XrPath path) { return path > 0 && path < g_paths.size() ? g_paths[static_cast<size_t>(path)].c_str() : ""; }

constexpr const char* kTouch = "/interaction_profiles/oculus/touch_controller";

// Whether the Touch controller has this, as OpenXR's specification lists it (XR_ERROR_PATH_UNSUPPORTED otherwise, as a real runtime says).
bool TouchHas(int side, const std::string& rest) {
    static const char* const both[] = {"input/squeeze/value", "input/trigger/value", "input/trigger/touch", "input/thumbstick", "input/thumbstick/x",
                                       "input/thumbstick/y", "input/thumbstick/click", "input/thumbstick/touch", "input/thumbrest/touch",
                                       "input/grip/pose", "input/aim/pose", "output/haptic"};
    static const char* const left[] = {"input/x/click", "input/x/touch", "input/y/click", "input/y/touch", "input/menu/click"};
    static const char* const right[] = {"input/a/click", "input/a/touch", "input/b/click", "input/b/touch", "input/system/click"};
    for (const char* p : both)
        if (rest == p)
            return true;
    for (const char* p : left)
        if (side == 0 && rest == p)
            return true;
    for (const char* p : right)
        if (side == 1 && rest == p)
            return true;
    return false;
}
int SideOf(const std::string& path, std::string& rest) {
    for (int side = 0; side < 2; ++side) {
        const std::string hand = side ? "/user/hand/right" : "/user/hand/left";
        if (path.compare(0, hand.size(), hand) == 0 && (path.size() == hand.size() || path[hand.size()] == '/')) {
            rest = path.size() > hand.size() ? path.substr(hand.size() + 1) : "";
            return side;
        }
    }
    return -1;
}
// Which of an action's three reads a subaction path asks for; -1 for one it hasn't.
int ReadOf(const Action& a, XrPath sub) {
    if (sub == XR_NULL_PATH)
        return 0;
    for (XrPath p : a.subs)
        if (p == sub) {
            std::string rest;
            return SideOf(TextOf(sub), rest) + 1;
        }
    return -1;
}

// ---- The instance ----

XrResult XRAPI_CALL EnumerateInstanceExtensionProperties(const char* layer, uint32_t capacity, uint32_t* count, XrExtensionProperties* props) {
    if (layer)
        return XR_ERROR_API_LAYER_NOT_PRESENT;
    *count = 1;
    if (!capacity)
        return XR_SUCCESS;
    strcpy_s(props[0].extensionName, XR_KHR_D3D11_ENABLE_EXTENSION_NAME);
    props[0].extensionVersion = XR_KHR_D3D11_enable_SPEC_VERSION;
    return XR_SUCCESS;
}

int g_token = 0;  // (its address: the instance's and the action set's handle)
int g_setToken = 0;

XrResult XRAPI_CALL CreateInstance(const XrInstanceCreateInfo* info, XrInstance* instance) {
    std::lock_guard hold(g_lock);
    for (uint32_t i = 0; i < info->enabledExtensionCount; ++i)
        if (std::strcmp(info->enabledExtensionNames[i], XR_KHR_D3D11_ENABLE_EXTENSION_NAME) != 0)
            return Refuse(XR_ERROR_EXTENSION_NOT_PRESENT, info->enabledExtensionNames[i]);
    if (g_instance)
        return Refuse(XR_ERROR_LIMIT_REACHED, "a second instance while one is there");
    g_instance = true;
    *instance = To<XrInstance>(&g_token);
    Say("instance made for %s", info->applicationInfo.applicationName);
    return XR_SUCCESS;
}

void EndSession() {
    if (!g_session)
        return;
    if (g_session->device)
        g_session->device->Release();
    delete g_session;
    g_session = nullptr;
}

XrResult XRAPI_CALL DestroyInstance(XrInstance) {
    std::lock_guard hold(g_lock);
    EndSession();
    g_actions.clear();  // (a bench run makes a handful: not worth freeing under a frame)
    g_profileTaken = false;
    g_events.clear();
    g_instance = false;
    Say("instance destroyed");
    return XR_SUCCESS;
}

XrResult XRAPI_CALL GetInstanceProperties(XrInstance, XrInstanceProperties* p) {
    strcpy_s(p->runtimeName, "BF3 VR simulated headset (bench)");
    p->runtimeVersion = XR_MAKE_VERSION(1, 0, 0);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL PollEvent(XrInstance, XrEventDataBuffer* event) {
    std::lock_guard hold(g_lock);
    if (g_events.empty())
        return XR_EVENT_UNAVAILABLE;
    *event = g_events.front();
    g_events.pop_front();
    return XR_SUCCESS;
}

XrResult XRAPI_CALL ResultToString(XrInstance, XrResult value, char buffer[XR_MAX_RESULT_STRING_SIZE]) {
    switch (value) {
#define NAME(n, v) \
    case n: strcpy_s(buffer, XR_MAX_RESULT_STRING_SIZE, #n); return XR_SUCCESS;
        NAME(XR_SUCCESS, 0)
        NAME(XR_SESSION_NOT_FOCUSED, 0)
        NAME(XR_FRAME_DISCARDED, 0)
        NAME(XR_ERROR_CALL_ORDER_INVALID, 0)
        NAME(XR_ERROR_PATH_UNSUPPORTED, 0)
        NAME(XR_ERROR_EXTENSION_NOT_PRESENT, 0)
        NAME(XR_ERROR_VALIDATION_FAILURE, 0)
        NAME(XR_ERROR_SESSION_NOT_RUNNING, 0)
        NAME(XR_ERROR_ACTIONSETS_ALREADY_ATTACHED, 0)
        NAME(XR_ERROR_LIMIT_REACHED, 0)
#undef NAME
    default: sprintf_s(buffer, XR_MAX_RESULT_STRING_SIZE, "XR result %d", static_cast<int>(value)); return XR_SUCCESS;
    }
}

constexpr XrSystemId kSystem = 1;

XrResult XRAPI_CALL GetSystem(XrInstance, const XrSystemGetInfo* info, XrSystemId* system) {
    if (info->formFactor != XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY)
        return XR_ERROR_FORM_FACTOR_UNSUPPORTED;
    *system = kSystem;
    return XR_SUCCESS;
}

XrResult XRAPI_CALL GetSystemProperties(XrInstance, XrSystemId system, XrSystemProperties* p) {
    p->systemId = system;
    p->vendorId = 0;
    strcpy_s(p->systemName, "Simulated headset");
    p->graphicsProperties = {4096, 4096, 16};
    p->trackingProperties = {XR_TRUE, XR_TRUE};
    return XR_SUCCESS;
}

XrResult XRAPI_CALL EnumerateViewConfigurationViews(XrInstance, XrSystemId, XrViewConfigurationType type, uint32_t capacity, uint32_t* count,
                                                    XrViewConfigurationView* views) {
    if (type != XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO)
        return XR_ERROR_VIEW_CONFIGURATION_TYPE_UNSUPPORTED;
    *count = 2;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < 2)
        return XR_ERROR_SIZE_INSUFFICIENT;
    for (int i = 0; i < 2; ++i) {
        views[i].recommendedImageRectWidth = kEyeWidth, views[i].maxImageRectWidth = 4096;
        views[i].recommendedImageRectHeight = kEyeHeight, views[i].maxImageRectHeight = 4096;
        views[i].recommendedSwapchainSampleCount = 1, views[i].maxSwapchainSampleCount = 1;
    }
    return XR_SUCCESS;
}

// The first graphics card, as the game takes it.
XrResult XRAPI_CALL GetD3D11GraphicsRequirements(XrInstance, XrSystemId, XrGraphicsRequirementsD3D11KHR* r) {
    r->minFeatureLevel = D3D_FEATURE_LEVEL_11_0;
    r->adapterLuid = {};
    IDXGIFactory1* factory = nullptr;
    IDXGIAdapter* adapter = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
        if (SUCCEEDED(factory->EnumAdapters(0, &adapter))) {
            DXGI_ADAPTER_DESC d{};
            adapter->GetDesc(&d);
            r->adapterLuid = d.AdapterLuid;
            adapter->Release();
        }
        factory->Release();
    }
    return XR_SUCCESS;
}

XrResult XRAPI_CALL StringToPath(XrInstance, const char* text, XrPath* path) {
    std::lock_guard hold(g_lock);
    if (!text || text[0] != '/')
        return XR_ERROR_PATH_FORMAT_INVALID;
    *path = PathOf(text);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL PathToString(XrInstance, XrPath path, uint32_t capacity, uint32_t* count, char* buffer) {
    std::lock_guard hold(g_lock);
    const char* text = TextOf(path);
    if (!text[0])
        return XR_ERROR_PATH_INVALID;
    *count = static_cast<uint32_t>(std::strlen(text)) + 1;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < *count)
        return XR_ERROR_SIZE_INSUFFICIENT;
    std::memcpy(buffer, text, *count);
    return XR_SUCCESS;
}

// ---- The session and its frames ----

XrResult XRAPI_CALL CreateSession(XrInstance, const XrSessionCreateInfo* info, XrSession* session) {
    std::lock_guard hold(g_lock);
    const auto* binding = static_cast<const XrGraphicsBindingD3D11KHR*>(info->next);
    if (!binding || binding->type != XR_TYPE_GRAPHICS_BINDING_D3D11_KHR || !binding->device)
        return Refuse(XR_ERROR_GRAPHICS_DEVICE_INVALID, "a session without a Direct3D 11 device");
    if (g_session)
        return Refuse(XR_ERROR_LIMIT_REACHED, "a second session");
    g_session = new Session;
    g_session->device = binding->device;
    g_session->device->AddRef();
    *session = To<XrSession>(g_session);
    Say("session made");
    SetState(XR_SESSION_STATE_READY);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL DestroySession(XrSession) {
    std::lock_guard hold(g_lock);
    EndSession();
    return XR_SUCCESS;
}

XrResult XRAPI_CALL BeginSession(XrSession, const XrSessionBeginInfo*) {
    std::lock_guard hold(g_lock);
    if (g_session->running)
        return Refuse(XR_ERROR_SESSION_RUNNING, "xrBeginSession twice");
    g_session->running = true;
    SetState(XR_SESSION_STATE_SYNCHRONIZED);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL EndSessionCall(XrSession) {
    std::lock_guard hold(g_lock);
    g_session->running = false;
    SetState(XR_SESSION_STATE_IDLE);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL RequestExitSession(XrSession) {
    std::lock_guard hold(g_lock);
    SetState(XR_SESSION_STATE_STOPPING);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL WaitFrame(XrSession, const XrFrameWaitInfo*, XrFrameState* frame) {
    const XrTime period = static_cast<XrTime>(1e9 / kHertz);
    XrTime wake = 0;
    {
        std::lock_guard hold(g_lock);
        if (!g_session->running)
            return Refuse(XR_ERROR_SESSION_NOT_RUNNING, "xrWaitFrame");
        if (g_session->waited)
            return Refuse(XR_ERROR_CALL_ORDER_INVALID, "xrWaitFrame twice without xrBeginFrame (a real runtime would hang here)");
        // The screen's next refresh: the one after the last frame's, or with a frame late the next to come.
        const XrTime now = Now();
        wake = (now / period + 1) * period;
        if (wake <= g_session->display - period)
            wake += period;
    }
    for (XrTime left; (left = wake - Now()) > 0;)
        Sleep(left > 2000000 ? static_cast<DWORD>(left / 1000000 - 1) : 0);
    std::lock_guard hold(g_lock);
    RunScript();
    // The states a runtime walks through: focused once frames come, only synchronized with the headset off.
    if (!g_world.Worn()) {
        if (g_session->state == XR_SESSION_STATE_FOCUSED)
            SetState(XR_SESSION_STATE_VISIBLE);
        if (g_session->state == XR_SESSION_STATE_VISIBLE)
            SetState(XR_SESSION_STATE_SYNCHRONIZED);
    } else if (g_session->state == XR_SESSION_STATE_SYNCHRONIZED) {
        SetState(XR_SESSION_STATE_VISIBLE);
    } else if (g_session->state == XR_SESSION_STATE_VISIBLE) {
        SetState(XR_SESSION_STATE_FOCUSED);
    }
    g_session->waited = true;
    g_session->display = wake + period;
    frame->predictedDisplayTime = g_session->display;
    frame->predictedDisplayPeriod = period;
    frame->shouldRender = g_world.Worn() && (g_session->state == XR_SESSION_STATE_VISIBLE || g_session->state == XR_SESSION_STATE_FOCUSED);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL BeginFrame(XrSession, const XrFrameBeginInfo*) {
    std::lock_guard hold(g_lock);
    if (!g_session->waited)
        return Refuse(XR_ERROR_CALL_ORDER_INVALID, "xrBeginFrame without xrWaitFrame");
    g_session->waited = false;
    const bool dropped = g_session->begun;
    g_session->begun = true;
    return dropped ? Refuse(XR_FRAME_DISCARDED, "xrBeginFrame with the last frame never ended") : XR_SUCCESS;
}

// One eye's picture as handed over, into a 24-bit BMP.
bool SavePicture(const XrSwapchainSubImage& sub, const std::wstring& file) {
    Chain* chain = Of<Chain>(sub.swapchain);
    if (!chain || chain->last < 0)
        return false;
    ID3D11Texture2D* source = chain->image[chain->last];
    D3D11_TEXTURE2D_DESC d{};
    source->GetDesc(&d);
    const bool bgr = d.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS;
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = d.MiscFlags = 0;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* copy = nullptr;
    ID3D11DeviceContext* context = nullptr;
    if (FAILED(g_session->device->CreateTexture2D(&d, nullptr, &copy)))
        return false;
    g_session->device->GetImmediateContext(&context);
    context->CopyResource(copy, source);
    D3D11_MAPPED_SUBRESOURCE m{};
    bool ok = false;
    if (SUCCEEDED(context->Map(copy, 0, D3D11_MAP_READ, 0, &m))) {
        const int x0 = sub.imageRect.offset.x, y0 = sub.imageRect.offset.y, w = sub.imageRect.extent.width, h = sub.imageRect.extent.height;
        if (x0 >= 0 && y0 >= 0 && w > 0 && h > 0 && x0 + w <= static_cast<int>(d.Width) && y0 + h <= static_cast<int>(d.Height)) {
            const DWORD stride = (static_cast<DWORD>(w) * 3 + 3) & ~3u;
            BITMAPFILEHEADER fh{};
            BITMAPINFOHEADER ih{};
            fh.bfType = 0x4D42;
            fh.bfOffBits = sizeof(fh) + sizeof(ih);
            fh.bfSize = fh.bfOffBits + stride * h;
            ih.biSize = sizeof(ih);
            ih.biWidth = w, ih.biHeight = h;
            ih.biPlanes = 1, ih.biBitCount = 24;
            std::vector<BYTE> row(stride);
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(&fh), sizeof(fh));
            out.write(reinterpret_cast<const char*>(&ih), sizeof(ih));
            for (int y = h - 1; y >= 0; --y) {
                const BYTE* p = static_cast<const BYTE*>(m.pData) + static_cast<size_t>(y0 + y) * m.RowPitch + static_cast<size_t>(x0) * 4;
                for (int x = 0; x < w; ++x, p += 4) {
                    row[x * 3] = p[bgr ? 0 : 2];
                    row[x * 3 + 1] = p[1];
                    row[x * 3 + 2] = p[bgr ? 2 : 0];
                }
                out.write(reinterpret_cast<const char*>(row.data()), stride);
            }
            ok = out.good();
        }
        context->Unmap(copy, 0);
    }
    context->Release();
    copy->Release();
    return ok;
}

XrResult XRAPI_CALL EndFrame(XrSession, const XrFrameEndInfo* info) {
    std::lock_guard hold(g_lock);
    if (!g_session->begun)
        return Refuse(XR_ERROR_CALL_ORDER_INVALID, "xrEndFrame without xrBeginFrame");
    g_session->begun = false;
    ++g_counts.frames;
    if (!info->layerCount)
        ++g_counts.empty;
    for (uint32_t i = 0; i < info->layerCount; ++i) {
        const XrCompositionLayerBaseHeader* layer = info->layers[i];
        const std::wstring name(g_saveAs.begin(), g_saveAs.end());
        if (layer->type == XR_TYPE_COMPOSITION_LAYER_PROJECTION) {
            const auto* p = reinterpret_cast<const XrCompositionLayerProjection*>(layer);
            ++g_counts.projection;
            const Pose base = RoomPose(*Of<Space>(p->space), info->displayTime);
            const Pose head = g_world.At(simtrack::kHead, Seconds(info->displayTime));
            for (uint32_t v = 0; v < p->viewCount; ++v) {
                const Chain* chain = Of<Chain>(p->views[v].subImage.swapchain);
                if (chain && chain->held >= 0)
                    return Refuse(XR_ERROR_CALL_ORDER_INVALID, "a picture handed over before it was released");
                g_counts.lag = std::max(g_counts.lag, simtrack::Apart((base * FromXr(p->views[v].pose)).q, head.q));
            }
            if (!g_saveAs.empty() && p->viewCount == 2) {
                const bool left = SavePicture(p->views[0].subImage, Beside(name + L"_left.bmp"));
                const bool right = SavePicture(p->views[1].subImage, Beside(name + L"_right.bmp"));
                Say("save %s: %s", g_saveAs.c_str(), left && right ? "both eyes" : "FAILED");
                g_saveAs.clear();
            }
        } else if (layer->type == XR_TYPE_COMPOSITION_LAYER_QUAD) {
            ++g_counts.quad;
            if (!g_saveAs.empty()) {
                const bool flat = SavePicture(reinterpret_cast<const XrCompositionLayerQuad*>(layer)->subImage, Beside(name + L"_left.bmp"));
                Say("save %s: %s", g_saveAs.c_str(), flat ? "the flat screen (one picture, the left's name)" : "FAILED");
                g_saveAs.clear();
            }
        }
    }
    const double now = Seconds(Now());
    if (now - g_counts.at >= 1.0) {
        const Vec h = g_world.At(simtrack::kHead, now).p, l = g_world.At(0, now).p, r = g_world.At(1, now).p;
        Say("second: %u frames (%u in stereo, %u flat, %u with nothing), the eyes up to %.2f deg off the head; buzz left %u right %u; refused so far %u; "
            "head %.2f %.2f %.2f left %.2f %.2f %.2f right %.2f %.2f %.2f",
            g_counts.frames, g_counts.projection, g_counts.quad, g_counts.empty, g_counts.lag, g_counts.buzz[0], g_counts.buzz[1], g_refused, h.x, h.y, h.z,
            l.x, l.y, l.z, r.x, r.y, r.z);
        g_counts = {};
        g_counts.at = now;
    }
    return XR_SUCCESS;
}

XrResult XRAPI_CALL LocateViews(XrSession, const XrViewLocateInfo* info, XrViewState* state, uint32_t capacity, uint32_t* count, XrView* views) {
    std::lock_guard hold(g_lock);
    *count = 2;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < 2)
        return XR_ERROR_SIZE_INSUFFICIENT;
    state->viewStateFlags = XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_TRACKED_BIT |
                            XR_VIEW_STATE_POSITION_TRACKED_BIT;
    const Pose head = simtrack::Inverse(RoomPose(*Of<Space>(info->space), info->displayTime)) *
                      g_world.At(simtrack::kHead, Seconds(info->displayTime));
    for (int i = 0; i < 2; ++i) {
        views[i].pose = ToXr(head * Pose{{}, {i ? kHalfIpd : -kHalfIpd, 0, 0}});
        views[i].fov = {-(i ? kInner : kOuter) * simtrack::kDegree, (i ? kOuter : kInner) * simtrack::kDegree, kUp * simtrack::kDegree,
                        -kDown * simtrack::kDegree};
    }
    return XR_SUCCESS;
}

// ---- Spaces ----

XrResult XRAPI_CALL CreateReferenceSpace(XrSession, const XrReferenceSpaceCreateInfo* info, XrSpace* space) {
    Space::Kind kind;
    switch (info->referenceSpaceType) {
    case XR_REFERENCE_SPACE_TYPE_LOCAL: kind = Space::kRoom; break;
    case XR_REFERENCE_SPACE_TYPE_STAGE: kind = Space::kStage; break;
    case XR_REFERENCE_SPACE_TYPE_VIEW: kind = Space::kView; break;
    default: return Refuse(XR_ERROR_REFERENCE_SPACE_UNSUPPORTED, "a space of another type");
    }
    *space = To<XrSpace>(new Space{kind, 0, FromXr(info->poseInReferenceSpace)});
    return XR_SUCCESS;
}

XrResult XRAPI_CALL CreateActionSpace(XrSession, const XrActionSpaceCreateInfo* info, XrSpace* space) {
    std::lock_guard hold(g_lock);
    const Action* a = Of<Action>(info->action);
    if (a->type != XR_ACTION_TYPE_POSE_INPUT)
        return Refuse(XR_ERROR_ACTION_TYPE_MISMATCH, a->name.c_str());
    const int read = ReadOf(*a, info->subactionPath);
    if (read < 0)
        return Refuse(XR_ERROR_PATH_UNSUPPORTED, a->name.c_str());
    for (const Binding& b : a->bound)
        if (read == 0 || b.side == read - 1) {
            *space = To<XrSpace>(new Space{b.control == "aim/pose" ? Space::kAim : Space::kGrip, b.side, FromXr(info->poseInActionSpace)});
            return XR_SUCCESS;
        }
    // Bound to nothing: a space all the same, never located (a side no hand has).
    *space = To<XrSpace>(new Space{Space::kGrip, -1, {}});
    return XR_SUCCESS;
}

XrResult XRAPI_CALL DestroySpace(XrSpace space) {
    std::lock_guard hold(g_lock);
    delete Of<Space>(space);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL LocateSpace(XrSpace space, XrSpace base, XrTime time, XrSpaceLocation* out) {
    std::lock_guard hold(g_lock);
    const Space &s = *Of<Space>(space), &b = *Of<Space>(base);
    auto* velocity = static_cast<XrSpaceVelocity*>(out->next);
    while (velocity && velocity->type != XR_TYPE_SPACE_VELOCITY)
        velocity = static_cast<XrSpaceVelocity*>(velocity->next);
    if (velocity)
        velocity->velocityFlags = 0;
    out->locationFlags = 0;
    out->pose = {{0, 0, 0, 1}, {0, 0, 0}};
    if (time <= 0)
        return Refuse(XR_ERROR_TIME_INVALID, "xrLocateSpace");
    if (s.side < 0 || b.side < 0 || !Here(s) || !Here(b))
        return XR_SUCCESS;
    auto there = [&](XrTime t) { return simtrack::Inverse(RoomPose(b, t)) * RoomPose(s, t); };
    out->pose = ToXr(there(time));
    out->locationFlags = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT |
                         XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
    if (velocity) {
        const XrTime step = 2000000;
        const Pose before = there(time - step), after = there(time + step);
        const float dt = 2 * static_cast<float>(step) / 1e9f;
        const Vec v = (after.p - before.p) * (1 / dt), w = simtrack::Spin(before.q, after.q, dt);
        velocity->linearVelocity = {v.x, v.y, v.z};
        velocity->angularVelocity = {w.x, w.y, w.z};
        velocity->velocityFlags = XR_SPACE_VELOCITY_LINEAR_VALID_BIT | XR_SPACE_VELOCITY_ANGULAR_VALID_BIT;
    }
    return XR_SUCCESS;
}

// ---- Swapchains ----

constexpr int64_t kFormats[] = {DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM};

XrResult XRAPI_CALL EnumerateSwapchainFormats(XrSession, uint32_t capacity, uint32_t* count, int64_t* formats) {
    *count = static_cast<uint32_t>(std::size(kFormats));
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < *count)
        return XR_ERROR_SIZE_INSUFFICIENT;
    std::copy(std::begin(kFormats), std::end(kFormats), formats);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL CreateSwapchain(XrSession, const XrSwapchainCreateInfo* info, XrSwapchain* out) {
    std::lock_guard hold(g_lock);
    if (std::find(std::begin(kFormats), std::end(kFormats), info->format) == std::end(kFormats))
        return Refuse(XR_ERROR_SWAPCHAIN_FORMAT_UNSUPPORTED, "xrCreateSwapchain");
    D3D11_TEXTURE2D_DESC d{};
    d.Width = info->width, d.Height = info->height;
    d.MipLevels = info->mipCount, d.ArraySize = info->arraySize;
    // (Typeless, as the runtimes make them: a view of the picture names its own format.)
    const bool rgba = info->format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || info->format == DXGI_FORMAT_R8G8B8A8_UNORM;
    d.Format = rgba ? DXGI_FORMAT_R8G8B8A8_TYPELESS : DXGI_FORMAT_B8G8R8A8_TYPELESS;
    d.SampleDesc.Count = info->sampleCount;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    auto* chain = new Chain;
    chain->info = *info;
    for (int i = 0; i < kImages; ++i) {
        ID3D11Texture2D* t = nullptr;
        if (FAILED(g_session->device->CreateTexture2D(&d, nullptr, &t))) {
            for (ID3D11Texture2D* made : chain->image)
                made->Release();
            delete chain;
            return Refuse(XR_ERROR_RUNTIME_FAILURE, "a swapchain's texture");
        }
        chain->image.push_back(t);
    }
    *out = To<XrSwapchain>(chain);
    Say("swapchain %ux%u format %lld", info->width, info->height, info->format);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL DestroySwapchain(XrSwapchain swapchain) {
    std::lock_guard hold(g_lock);
    Chain* chain = Of<Chain>(swapchain);
    for (ID3D11Texture2D* t : chain->image)
        t->Release();
    delete chain;
    return XR_SUCCESS;
}

XrResult XRAPI_CALL EnumerateSwapchainImages(XrSwapchain swapchain, uint32_t capacity, uint32_t* count, XrSwapchainImageBaseHeader* images) {
    std::lock_guard hold(g_lock);
    const Chain* chain = Of<Chain>(swapchain);
    *count = kImages;
    if (!capacity)
        return XR_SUCCESS;
    if (capacity < kImages)
        return XR_ERROR_SIZE_INSUFFICIENT;
    auto* out = reinterpret_cast<XrSwapchainImageD3D11KHR*>(images);
    for (int i = 0; i < kImages; ++i)
        out[i].texture = chain->image[i];
    return XR_SUCCESS;
}

XrResult XRAPI_CALL AcquireSwapchainImage(XrSwapchain swapchain, const XrSwapchainImageAcquireInfo*, uint32_t* index) {
    std::lock_guard hold(g_lock);
    Chain* chain = Of<Chain>(swapchain);
    if (chain->held >= 0)
        return Refuse(XR_ERROR_CALL_ORDER_INVALID, "xrAcquireSwapchainImage with one still held");
    chain->held = chain->next;
    chain->next = (chain->next + 1) % kImages;
    chain->waited = false;
    *index = static_cast<uint32_t>(chain->held);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL WaitSwapchainImage(XrSwapchain swapchain, const XrSwapchainImageWaitInfo*) {
    std::lock_guard hold(g_lock);
    Chain* chain = Of<Chain>(swapchain);
    if (chain->held < 0 || chain->waited)
        return Refuse(XR_ERROR_CALL_ORDER_INVALID, "xrWaitSwapchainImage");
    chain->waited = true;
    return XR_SUCCESS;
}

XrResult XRAPI_CALL ReleaseSwapchainImage(XrSwapchain swapchain, const XrSwapchainImageReleaseInfo*) {
    std::lock_guard hold(g_lock);
    Chain* chain = Of<Chain>(swapchain);
    if (chain->held < 0 || !chain->waited)
        return Refuse(XR_ERROR_CALL_ORDER_INVALID, "xrReleaseSwapchainImage");
    chain->last = chain->held;
    chain->held = -1;
    return XR_SUCCESS;
}

// ---- Actions ----

XrResult XRAPI_CALL CreateActionSet(XrInstance, const XrActionSetCreateInfo*, XrActionSet* set) {
    *set = To<XrActionSet>(&g_setToken);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroyActionSet(XrActionSet) { return XR_SUCCESS; }

XrResult XRAPI_CALL CreateAction(XrActionSet, const XrActionCreateInfo* info, XrAction* action) {
    std::lock_guard hold(g_lock);
    if (g_session && g_session->attached)
        return Refuse(XR_ERROR_ACTIONSETS_ALREADY_ATTACHED, info->actionName);
    for (const Action* a : g_actions)
        if (a->name == info->actionName)
            return Refuse(XR_ERROR_NAME_DUPLICATED, info->actionName);
    auto* a = new Action;
    a->type = info->actionType;
    a->name = info->actionName;
    a->subs.assign(info->subactionPaths, info->subactionPaths + info->countSubactionPaths);
    g_actions.push_back(a);
    *action = To<XrAction>(a);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroyAction(XrAction action) {
    std::lock_guard hold(g_lock);
    std::erase(g_actions, Of<Action>(action));
    return XR_SUCCESS;
}

// The Touch's bindings alone: it is the controller here, and another profile's are turned down as a runtime that doesn't know it would.
XrResult XRAPI_CALL SuggestInteractionProfileBindings(XrInstance, const XrInteractionProfileSuggestedBinding* info) {
    std::lock_guard hold(g_lock);
    if (g_session && g_session->attached)
        return Refuse(XR_ERROR_ACTIONSETS_ALREADY_ATTACHED, "bindings after the action sets were attached");
    if (std::strcmp(TextOf(info->interactionProfile), kTouch) != 0)
        return XR_ERROR_PATH_UNSUPPORTED;
    std::vector<std::pair<Action*, Binding>> taken;
    for (uint32_t i = 0; i < info->countSuggestedBindings; ++i) {
        const XrActionSuggestedBinding& s = info->suggestedBindings[i];
        const std::string path = TextOf(s.binding);
        std::string rest;
        const int side = SideOf(path, rest);
        if (side < 0 || !TouchHas(side, rest))
            return Refuse(XR_ERROR_PATH_UNSUPPORTED, path.c_str());
        taken.push_back({Of<Action>(s.action), {s.binding, side, rest.substr(rest.find('/') + 1)}});
    }
    for (Action* a : g_actions)
        a->bound.clear();
    for (auto& [action, binding] : taken)
        action->bound.push_back(binding);
    g_profileTaken = true;
    Say("the Touch controller's %u bindings taken", info->countSuggestedBindings);
    return XR_SUCCESS;
}

XrResult XRAPI_CALL AttachSessionActionSets(XrSession, const XrSessionActionSetsAttachInfo*) {
    std::lock_guard hold(g_lock);
    if (g_session->attached)
        return Refuse(XR_ERROR_ACTIONSETS_ALREADY_ATTACHED, "xrAttachSessionActionSets twice");
    g_session->attached = true;
    return XR_SUCCESS;
}

XrResult XRAPI_CALL GetCurrentInteractionProfile(XrSession, XrPath, XrInteractionProfileState* state) {
    std::lock_guard hold(g_lock);
    if (!g_session->attached)
        return Refuse(XR_ERROR_ACTIONSET_NOT_ATTACHED, "xrGetCurrentInteractionProfile");
    state->interactionProfile = g_profileTaken ? PathOf(kTouch) : XR_NULL_PATH;
    return XR_SUCCESS;
}

XrResult XRAPI_CALL SyncActions(XrSession, const XrActionsSyncInfo*) {
    std::lock_guard hold(g_lock);
    if (!g_session->attached)
        return Refuse(XR_ERROR_ACTIONSET_NOT_ATTACHED, "xrSyncActions");
    const bool focused = g_session->state == XR_SESSION_STATE_FOCUSED;
    const XrTime now = Now();
    const double at = Seconds(now);
    for (Action* a : g_actions)
        for (int r = 0; r < 3; ++r) {
            float x = 0, y = 0;
            bool active = false;
            for (const Binding& b : a->bound) {
                if (!focused || (r && b.side != r - 1))
                    continue;
                active = true;
                if (a->type == XR_ACTION_TYPE_VECTOR2F_INPUT) {
                    x = g_world.Control(b.side, b.control + "/x", at);
                    y = g_world.Control(b.side, b.control + "/y", at);
                } else if (const float v = g_world.Control(b.side, b.control, at); std::fabs(v) > std::fabs(x)) {
                    x = v;
                }
            }
            if (a->type == XR_ACTION_TYPE_BOOLEAN_INPUT)
                x = x > 0.5f ? 1.0f : 0.0f;
            Action::Read& was = a->read[r];
            was.changed = active && was.active && (x != was.x || y != was.y);
            if (was.changed)
                was.since = now;
            was.x = x, was.y = y, was.active = active;
        }
    return focused ? XR_SUCCESS : XR_SESSION_NOT_FOCUSED;
}

XrResult Read(const XrActionStateGetInfo* info, XrActionType type, Action::Read& out) {
    const Action* a = Of<Action>(info->action);
    if (!a)
        return Refuse(XR_ERROR_HANDLE_INVALID, "an action that isn't one");
    if (a->type != type)
        return Refuse(XR_ERROR_ACTION_TYPE_MISMATCH, a->name.c_str());
    const int r = ReadOf(*a, info->subactionPath);
    if (r < 0)
        return Refuse(XR_ERROR_PATH_UNSUPPORTED, a->name.c_str());
    out = a->read[r];
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetActionStateBoolean(XrSession, const XrActionStateGetInfo* info, XrActionStateBoolean* state) {
    std::lock_guard hold(g_lock);
    Action::Read r;
    const XrResult result = Read(info, XR_ACTION_TYPE_BOOLEAN_INPUT, r);
    state->currentState = r.x > 0.5f, state->changedSinceLastSync = r.changed, state->lastChangeTime = r.since, state->isActive = r.active;
    return result;
}
XrResult XRAPI_CALL GetActionStateFloat(XrSession, const XrActionStateGetInfo* info, XrActionStateFloat* state) {
    std::lock_guard hold(g_lock);
    Action::Read r;
    const XrResult result = Read(info, XR_ACTION_TYPE_FLOAT_INPUT, r);
    state->currentState = r.x, state->changedSinceLastSync = r.changed, state->lastChangeTime = r.since, state->isActive = r.active;
    return result;
}
XrResult XRAPI_CALL GetActionStateVector2f(XrSession, const XrActionStateGetInfo* info, XrActionStateVector2f* state) {
    std::lock_guard hold(g_lock);
    Action::Read r;
    const XrResult result = Read(info, XR_ACTION_TYPE_VECTOR2F_INPUT, r);
    state->currentState = {r.x, r.y}, state->changedSinceLastSync = r.changed, state->lastChangeTime = r.since, state->isActive = r.active;
    return result;
}

XrResult XRAPI_CALL EnumerateBoundSourcesForAction(XrSession, const XrBoundSourcesForActionEnumerateInfo* info, uint32_t capacity, uint32_t* count,
                                                   XrPath* sources) {
    std::lock_guard hold(g_lock);
    const Action* a = Of<Action>(info->action);
    // (An output's source is never named, as SteamVR has it: the mod took that for a controller that can't buzz, #17.)
    *count = a->type == XR_ACTION_TYPE_VIBRATION_OUTPUT ? 0 : static_cast<uint32_t>(a->bound.size());
    if (!capacity || !*count)
        return XR_SUCCESS;
    if (capacity < *count)
        return XR_ERROR_SIZE_INSUFFICIENT;
    for (size_t i = 0; i < a->bound.size(); ++i)
        sources[i] = a->bound[i].path;
    return XR_SUCCESS;
}

// Every buzz the mod asks for, said: which hand, how hard, how long.
XrResult XRAPI_CALL ApplyHapticFeedback(XrSession, const XrHapticActionInfo* info, const XrHapticBaseHeader* haptic) {
    std::lock_guard hold(g_lock);
    const Action* a = Of<Action>(info->action);
    if (a->type != XR_ACTION_TYPE_VIBRATION_OUTPUT)
        return Refuse(XR_ERROR_ACTION_TYPE_MISMATCH, a->name.c_str());
    if (g_session->state != XR_SESSION_STATE_FOCUSED)
        return XR_SESSION_NOT_FOCUSED;
    if (g_buzzRefused)
        return XR_ERROR_RUNTIME_FAILURE;  // (a script's own, never counted as the mod's mistake)
    const auto* v = reinterpret_cast<const XrHapticVibration*>(haptic);
    for (const Binding& b : a->bound) {
        ++g_counts.buzz[b.side];
        Say("buzz %s %.2f for %.0f ms at %.0f Hz", b.side ? "right" : "left", v->amplitude, static_cast<double>(v->duration) / 1e6, v->frequency);
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL StopHapticFeedback(XrSession, const XrHapticActionInfo*) { return XR_SUCCESS; }

XrResult XRAPI_CALL GetInstanceProcAddr(XrInstance, const char* name, PFN_xrVoidFunction* function) {
    static const struct {
        const char* name;
        PFN_xrVoidFunction function;
    } table[] = {
#define CALL(n, f) {"xr" #n, reinterpret_cast<PFN_xrVoidFunction>(static_cast<PFN_xr##n>(f))}
        CALL(GetInstanceProcAddr, GetInstanceProcAddr),
        CALL(EnumerateInstanceExtensionProperties, EnumerateInstanceExtensionProperties),
        CALL(CreateInstance, CreateInstance),
        CALL(DestroyInstance, DestroyInstance),
        CALL(GetInstanceProperties, GetInstanceProperties),
        CALL(PollEvent, PollEvent),
        CALL(ResultToString, ResultToString),
        CALL(GetSystem, GetSystem),
        CALL(GetSystemProperties, GetSystemProperties),
        CALL(EnumerateViewConfigurationViews, EnumerateViewConfigurationViews),
        CALL(GetD3D11GraphicsRequirementsKHR, GetD3D11GraphicsRequirements),
        CALL(StringToPath, StringToPath),
        CALL(PathToString, PathToString),
        CALL(CreateSession, CreateSession),
        CALL(DestroySession, DestroySession),
        CALL(BeginSession, BeginSession),
        CALL(EndSession, EndSessionCall),
        CALL(RequestExitSession, RequestExitSession),
        CALL(WaitFrame, WaitFrame),
        CALL(BeginFrame, BeginFrame),
        CALL(EndFrame, EndFrame),
        CALL(LocateViews, LocateViews),
        CALL(CreateReferenceSpace, CreateReferenceSpace),
        CALL(CreateActionSpace, CreateActionSpace),
        CALL(DestroySpace, DestroySpace),
        CALL(LocateSpace, LocateSpace),
        CALL(EnumerateSwapchainFormats, EnumerateSwapchainFormats),
        CALL(CreateSwapchain, CreateSwapchain),
        CALL(DestroySwapchain, DestroySwapchain),
        CALL(EnumerateSwapchainImages, EnumerateSwapchainImages),
        CALL(AcquireSwapchainImage, AcquireSwapchainImage),
        CALL(WaitSwapchainImage, WaitSwapchainImage),
        CALL(ReleaseSwapchainImage, ReleaseSwapchainImage),
        CALL(CreateActionSet, CreateActionSet),
        CALL(DestroyActionSet, DestroyActionSet),
        CALL(CreateAction, CreateAction),
        CALL(DestroyAction, DestroyAction),
        CALL(SuggestInteractionProfileBindings, SuggestInteractionProfileBindings),
        CALL(AttachSessionActionSets, AttachSessionActionSets),
        CALL(GetCurrentInteractionProfile, GetCurrentInteractionProfile),
        CALL(SyncActions, SyncActions),
        CALL(GetActionStateBoolean, GetActionStateBoolean),
        CALL(GetActionStateFloat, GetActionStateFloat),
        CALL(GetActionStateVector2f, GetActionStateVector2f),
        CALL(EnumerateBoundSourcesForAction, EnumerateBoundSourcesForAction),
        CALL(ApplyHapticFeedback, ApplyHapticFeedback),
        CALL(StopHapticFeedback, StopHapticFeedback),
#undef CALL
    };
    for (const auto& e : table)
        if (std::strcmp(e.name, name) == 0) {
            *function = e.function;
            return XR_SUCCESS;
        }
    *function = nullptr;
    return XR_ERROR_FUNCTION_UNSUPPORTED;
}

#include "netdelay.inl"

}  // namespace

// The loader's one way in (simxr.def).
extern "C" XrResult XRAPI_CALL xrNegotiateLoaderRuntimeInterface(const XrNegotiateLoaderInfo* loader, XrNegotiateRuntimeRequest* request) {
    if (!loader || !request || loader->structType != XR_LOADER_INTERFACE_STRUCT_LOADER_INFO || loader->minInterfaceVersion > 1 ||
        loader->maxInterfaceVersion < 1 || request->structType != XR_LOADER_INTERFACE_STRUCT_RUNTIME_REQUEST)
        return XR_ERROR_INITIALIZATION_FAILED;
    request->runtimeInterfaceVersion = 1;
    request->runtimeApiVersion = XR_MAKE_VERSION(1, 0, 34);
    request->getInstanceProcAddr = GetInstanceProcAddr;
    netdelay::Start();
    return XR_SUCCESS;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        g_self = self;
    return TRUE;
}
