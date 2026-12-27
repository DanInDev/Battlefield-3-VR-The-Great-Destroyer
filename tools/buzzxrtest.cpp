// The controllers' vibration the whole way, by the real OpenXR loader and the pretend headset (tools/pretendxr.cpp), no game and no SteamVR: the mod's own
// buzzrun.cpp, buzzpanel.cpp and profiles, the calls in input.cpp's order, for every controller in turn:
//   x1  each of the ten profiles, on a motor that gives nothing for a shorter pulse than its real one: both hands bound to their vibration, the hello pulse
//       felt in both, a rifle's shot felt, a 10 ms tick long enough, the log's line for each hand with what the runtime answered. The Index's and the Steam
//       Frame's: nobody has published what theirs drop, so nothing is claimed of them but that shot and tick go out exactly as asked
//   x2  the same tick and shot sent as before ("buzzleast 0") on a Quest's motor: neither felt (what x1's motor is worth)
//   x3  a runtime that refuses one path of the Touch's bindings (each in turn, every one but the vibration): all the others in, the vibration kept
//   x3b both hands' vibration refused: every input in as ever; x3c one hand's alone refused: the other's kept, every input in; in all of them the fingers'
//       touches, added as input.cpp adds them, still there after the path by path tries
//   x4  a runtime that doesn't know a profile at all: left alone after a few calls; the simple controller's own few inputs and its vibration taken
//   x5  SteamVR's way, no source named for an output: a binding of today no hint, an old one the hint in the headset, its picture painted and handed over
//   x5b the binding a player chose, by SteamVR's own files (pretend ones, in a folder of the test's own): without the vibration the hint, though all its inputs
//       are today's; with it none, though one is missing; its file not to be read: said so, never that the vibration is there; the default: said
//   x6  [controllers] vibration 0.5 half as strong, 0 nothing at all
//   buzzxrtest [<picture.bmp>]   (from the project folder or the worktree: it reads src\input.cpp for the Index's, the Touch's and the Frame's bindings)
// The exit code is the number of failed checks.

#include <windows.h>

#include <d3d11.h>

#define XR_USE_GRAPHICS_API_D3D11
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "../src/buzzpanel.h"
#include "../src/buzzrun.h"
#include "../src/xrprofiles.h"
#include "pretendxr.h"

// ---- the fingers' touches, as fingerfollow::Suggest adds them to every suggestion (one here) ----
XrAction g_touch = XR_NULL_HANDLE;
XrPath g_touchPath = XR_NULL_PATH;
XrResult WithTouches(XrInstance instance, const XrInteractionProfileSuggestedBinding& info, const char*) {
    std::vector<XrActionSuggestedBinding> with(info.suggestedBindings, info.suggestedBindings + info.countSuggestedBindings);
    with.push_back({g_touch, g_touchPath});
    XrInteractionProfileSuggestedBinding all = info;
    all.countSuggestedBindings = static_cast<uint32_t>(with.size());
    all.suggestedBindings = with.data();
    const XrResult r = xrSuggestInteractionProfileBindings(instance, &all);
    return XR_SUCCEEDED(r) ? r : xrSuggestInteractionProfileBindings(instance, &info);
}

// ---- what buzzrun.cpp says, kept ----
std::vector<std::string> g_lines, g_launch;
namespace logx {
void Write(const char* fmt, ...) {
    char text[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    g_lines.push_back(text);
}
}  // namespace logx
namespace launchreport {
void Line(const char* fmt, ...) {
    char text[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    g_launch.push_back(text);
}
}  // namespace launchreport

namespace {
int g_failed = 0, g_checks = 0;
void Report(const char* id, bool ok, const char* fmt, ...) {
    char text[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    ++g_checks;
    g_failed += ok ? 0 : 1;
    std::printf("%s %-3s %s\n", ok ? "ok  " : "FAIL", id, text);
}
bool Said(const std::vector<std::string>& lines, const std::string& part) {
    for (const std::string& l : lines)
        if (l.find(part) != std::string::npos)
            return true;
    return false;
}

using Paths = std::vector<std::string>;  // the inputs a profile is suggested with, both grips and thumbs among them

// The bindings of a profile input.cpp writes out itself, by its text: every path between its name and the end of its list.
Paths FromSource(const std::string& code, const char* from, const char* to) {
    Paths out;
    size_t at = code.find(from);
    const size_t end = at == std::string::npos ? at : code.find(to, at);
    while (at != std::string::npos && end != std::string::npos) {
        at = code.find("\"/user/hand/", at);
        if (at == std::string::npos || at > end)
            break;
        const size_t close = code.find('"', at + 1);
        out.push_back(code.substr(at + 1, close - at - 1));
        at = close + 1;
    }
    return out;
}

struct Pretend {
    ID3D11Device* device = nullptr;
    pretendxr::Block* block = nullptr;
    pretendxr::Pulses* pulses = nullptr;
    std::wstring name;
} g_pretend;

void Set(const wchar_t* word, const std::string& value) {
    const std::wstring w(value.begin(), value.end());
    SetEnvironmentVariableW(word, value.empty() ? nullptr : w.c_str());
}

// One start of the mod's: the instance, the session, the bindings as input.cpp suggests them, the headset worn and both controllers there.
struct Start {
    XrInstance instance = XR_NULL_HANDLE;
    XrSession session = XR_NULL_HANDLE;
    XrSpace head = XR_NULL_HANDLE;
    XrActionSet set = XR_NULL_HANDLE;
    XrAction haptics[2] = {}, trigger = XR_NULL_HANDLE, squeeze[2] = {};
    XrPath hands[2] = {}, profile = XR_NULL_PATH;
    bool bound = false, vibration = false;  // the profile's bindings in, with the vibration of both hands
    int buzzes = 0;                         // whose vibration: bit 0 the left's, bit 1 the right's
    bool touch = false;                     // the finger's touch in
    Paths missing;                          // the inputs not in

    XrPath Path(const std::string& s) {
        XrPath p = XR_NULL_PATH;
        xrStringToPath(instance, s.c_str(), &p);
        return p;
    }
    XrAction Action(XrActionType type, const char* name) {
        XrActionCreateInfo i{XR_TYPE_ACTION_CREATE_INFO};
        i.actionType = type;
        strcpy_s(i.actionName, name);
        strcpy_s(i.localizedActionName, name);
        XrAction a = XR_NULL_HANDLE;
        xrCreateAction(set, &i, &a);
        return a;
    }
    int Count(XrAction a) {
        XrBoundSourcesForActionEnumerateInfo b{XR_TYPE_BOUND_SOURCES_FOR_ACTION_ENUMERATE_INFO};
        b.action = a;
        uint32_t n = 0;
        xrEnumerateBoundSourcesForAction(session, &b, 0, &n, nullptr);
        return static_cast<int>(n);
    }
    int State() {
        XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
        int state = 0;
        while (xrPollEvent(instance, &e) == XR_SUCCESS) {
            if (e.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
                state = reinterpret_cast<const XrEventDataSessionStateChanged*>(&e)->state;
            e = {XR_TYPE_EVENT_DATA_BUFFER};
        }
        return state;
    }
    XrResult Send(int side, const buzzplan::Pulse& p) {  // input.cpp's SendBuzz
        XrHapticActionInfo i{XR_TYPE_HAPTIC_ACTION_INFO};
        i.action = haptics[side];
        XrHapticVibration v{XR_TYPE_HAPTIC_VIBRATION};
        v.duration = static_cast<XrDuration>(static_cast<double>(p.seconds) * 1e9 + 0.5);
        v.frequency = p.hertz;
        v.amplitude = p.amplitude;
        return xrApplyHapticFeedback(session, &i, reinterpret_cast<const XrHapticBaseHeader*>(&v));
    }
    void Buzz(int side, float amplitude, float seconds, buzzplan::Kind kind) {  // input.cpp's Buzz
        float hertz = 0.0f;
        if (buzzrun::Take(side, kind, amplitude, seconds, hertz))
            Send(side, {amplitude, seconds, hertz});
    }

    // refuse: the paths this runtime won't have; unbound: the ones a saved binding leaves out; silent: no source named for an output.
    bool Begin(const std::string& runtime, const char* profileName, const Paths& inputs, float leastMs, const std::string& refuse, const std::string& unbound, bool silent) {
        Set(pretendxr::kProfileWord, profileName);
        Set(pretendxr::kRuntimeWord, runtime);
        Set(pretendxr::kRefuseWord, refuse);
        Set(pretendxr::kUnboundWord, unbound);
        Set(pretendxr::kSilentWord, silent ? "1" : "");
        Set(pretendxr::kLeastWord, std::to_string(leastMs));
        std::vector<const char*> extensions = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME, "XR_VALVE_frame_controller_interaction"};
        for (const char* e : xrprofiles::kExtensions)
            extensions.push_back(e);
        XrInstanceCreateInfo ici{XR_TYPE_INSTANCE_CREATE_INFO};
        strcpy_s(ici.applicationInfo.applicationName, "buzzxrtest");
        ici.applicationInfo.apiVersion = XR_API_VERSION_1_0;
        ici.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        ici.enabledExtensionNames = extensions.data();
        if (XR_FAILED(xrCreateInstance(&ici, &instance)))
            return false;
        XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};
        xrGetInstanceProperties(instance, &ip);
        buzzrun::SetRuntime(ip.runtimeName);
        XrSystemGetInfo sgi{XR_TYPE_SYSTEM_GET_INFO};
        sgi.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        XrSystemId system = 0;
        xrGetSystem(instance, &sgi, &system);
        PFN_xrGetD3D11GraphicsRequirementsKHR requirements = nullptr;
        xrGetInstanceProcAddr(instance, "xrGetD3D11GraphicsRequirementsKHR", reinterpret_cast<PFN_xrVoidFunction*>(&requirements));
        XrGraphicsRequirementsD3D11KHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
        if (requirements)
            requirements(instance, system, &req);
        XrGraphicsBindingD3D11KHR graphics{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
        graphics.device = g_pretend.device;
        XrSessionCreateInfo sci{XR_TYPE_SESSION_CREATE_INFO};
        sci.next = &graphics;
        sci.systemId = system;
        if (XR_FAILED(xrCreateSession(instance, &sci, &session)))
            return false;
        XrReferenceSpaceCreateInfo rci{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        rci.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
        rci.poseInReferenceSpace.orientation.w = 1.0f;
        xrCreateReferenceSpace(session, &rci, &head);
        XrActionSetCreateInfo asi{XR_TYPE_ACTION_SET_CREATE_INFO};
        strcpy_s(asi.actionSetName, "gameplay");
        strcpy_s(asi.localizedActionSetName, "Gameplay");
        xrCreateActionSet(instance, &asi, &set);
        hands[0] = Path("/user/hand/left"), hands[1] = Path("/user/hand/right");
        trigger = Action(XR_ACTION_TYPE_FLOAT_INPUT, "fire");
        squeeze[0] = Action(XR_ACTION_TYPE_FLOAT_INPUT, "left_squeeze"), squeeze[1] = Action(XR_ACTION_TYPE_FLOAT_INPUT, "right_squeeze");
        haptics[0] = Action(XR_ACTION_TYPE_VIBRATION_OUTPUT, "haptic_left"), haptics[1] = Action(XR_ACTION_TYPE_VIBRATION_OUTPUT, "haptic_right");
        // (An action of its own for every other input, so that each can be asked for what it's bound to.)
        std::vector<XrActionSuggestedBinding> plain;
        std::vector<std::pair<XrAction, std::string>> asked;
        for (size_t i = 0; i < inputs.size(); ++i) {
            const std::string& p = inputs[i];
            XrAction a = XR_NULL_HANDLE;
            if (p == "/user/hand/right/input/trigger/value")
                a = trigger;
            else if (p.find("/squeeze/") != std::string::npos)
                a = squeeze[p.find("/right/") != std::string::npos ? 1 : 0];
            else
                a = Action(XR_ACTION_TYPE_FLOAT_INPUT, ("input_" + std::to_string(i)).c_str());
            plain.push_back({a, Path(p)});
            asked.push_back({a, p});
        }
        g_touch = Action(XR_ACTION_TYPE_BOOLEAN_INPUT, "touch"), g_touchPath = Path("/user/hand/right/input/trigger/touch");
        auto with = plain;
        with.push_back({haptics[0], Path("/user/hand/left/output/haptic")});
        with.push_back({haptics[1], Path("/user/hand/right/output/haptic")});
        profile = Path(profileName);
        const auto suggest = [&](const std::vector<XrActionSuggestedBinding>& b) {  // (input.cpp's SuggestOnce)
            XrInteractionProfileSuggestedBinding info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
            info.interactionProfile = profile;
            info.countSuggestedBindings = static_cast<uint32_t>(b.size());
            info.suggestedBindings = b.data();
            if (XR_SUCCEEDED(WithTouches(instance, info, profileName))) {
                buzzrun::NoteAccepted(profile, info);
                return true;
            }
            buzzrun::NoteRefused(profile, profileName, b);
            return false;
        };
        if (suggest(with))
            bound = true, buzzes = 3;
        else
            bound = suggest(plain);
        XrPath which = XR_NULL_PATH;  // (input.cpp's SuggestRest, after every profile's tries)
        int rescued = 0;
        if (buzzrun::Rescue(instance, haptics, &WithTouches, which, rescued) && which == profile)
            bound = true, buzzes = rescued;
        vibration = buzzes == 3;
        XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
        attach.countActionSets = 1;
        attach.actionSets = &set;
        xrAttachSessionActionSets(session, &attach);
        State();
        XrSessionBeginInfo sbi{XR_TYPE_SESSION_BEGIN_INFO};
        sbi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        xrBeginSession(session, &sbi);
        if (!g_pretend.block) {
            if (HANDLE m = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, g_pretend.name.c_str()))
                g_pretend.block = static_cast<pretendxr::Block*>(MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(pretendxr::Block)));
            if (HANDLE m = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, (g_pretend.name + L"_pulses").c_str()))
                g_pretend.pulses = static_cast<pretendxr::Pulses*>(MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(pretendxr::Pulses)));
        }
        if (!g_pretend.block || !g_pretend.pulses)
            return false;
        g_pretend.block->state = 5;
        g_pretend.block->tracked[0] = g_pretend.block->tracked[1] = 1;
        const bool worn = State() == XR_SESSION_STATE_FOCUSED;
        XrActiveActionSet active{set, XR_NULL_PATH};
        XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
        sync.countActiveActionSets = 1;
        sync.activeActionSets = &active;
        const bool synced = xrSyncActions(session, &sync) == XR_SUCCESS;
        for (const auto& a : asked)
            if (!Count(a.first))
                missing.push_back(a.second);
        touch = Count(g_touch) == 1;
        g_lines.clear(), g_launch.clear();
        for (int side = 0; side < 2; ++side) {  // (input.cpp's Sync and NoteBuzzProfile)
            XrInteractionProfileState now{XR_TYPE_INTERACTION_PROFILE_STATE};
            xrGetCurrentInteractionProfile(session, hands[side], &now);
            buzzrun::NoteProfile(instance, side, now.interactionProfile);
            if (Count(haptics[side]) == 0)
                buzzrun::NoSource(session, side, trigger, {side ? squeeze[1] : XrAction{XR_NULL_HANDLE}});
        }
        return worn && synced;
    }
    void Hello() {  // (input.cpp's BuzzStep)
        const int due = buzzrun::HelloDue((buzzes & 1) != 0, (buzzes & 2) != 0);
        XrResult results[2] = {XR_SUCCESS, XR_SUCCESS};
        for (int side = 0; side < 2; ++side)
            if (due & (1 << side))
                results[side] = Send(side, buzzrun::HelloPulse(side));
        if (due)
            buzzrun::SayHello(instance, session, due, haptics, results);
    }
    void End() {
        if (g_pretend.block) {
            g_pretend.block->state = 3;
            g_pretend.block->tracked[0] = g_pretend.block->tracked[1] = 0;
        }
        buzzrun::Drop();
        xrDestroySession(session);
        xrDestroyInstance(instance);
    }
};

int Newest() { return g_pretend.pulses ? g_pretend.pulses->count : 0; }
const pretendxr::Pulse& At(int i) {
    static const pretendxr::Pulse s_none{};
    return g_pretend.pulses ? g_pretend.pulses->pulse[i % pretendxr::kPulsesKept] : s_none;
}
void HelloAgain() { buzzrun::Read("buzzhello 0"), buzzrun::Read(""); }  // (once a start: a new one)

// The panel's picture as it lies in the headset's texture, to a file; the share of it that isn't its background.
float PanelPicture(const XrCompositionLayerQuad& quad, const char* file) {
    uint32_t n = 0;
    xrEnumerateSwapchainImages(quad.subImage.swapchain, 0, &n, nullptr);
    std::vector<XrSwapchainImageD3D11KHR> images(n, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
    xrEnumerateSwapchainImages(quad.subImage.swapchain, n, &n, reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data()));
    if (!n)
        return 0.0f;
    D3D11_TEXTURE2D_DESC d{};
    images[0].texture->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = 0;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    d.MiscFlags = 0;
    ID3D11Texture2D* copy = nullptr;
    if (FAILED(g_pretend.device->CreateTexture2D(&d, nullptr, &copy)))
        return 0.0f;
    ID3D11DeviceContext* context = nullptr;
    g_pretend.device->GetImmediateContext(&context);
    context->CopyResource(copy, images[0].texture);
    D3D11_MAPPED_SUBRESOURCE m{};
    size_t words = 0;
    std::vector<uint32_t> dots;
    if (SUCCEEDED(context->Map(copy, 0, D3D11_MAP_READ, 0, &m))) {
        for (UINT y = 0; y < d.Height; ++y)
            for (UINT x = 0; x < d.Width; ++x) {
                uint32_t dot = 0;
                std::memcpy(&dot, static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch + static_cast<size_t>(x) * 4, 4);
                dots.push_back(dot);
                words += (dot & 0xFF) > 100 && ((dot >> 16) & 0xFF) > 100;
            }
        context->Unmap(copy, 0);
    }
    copy->Release();
    context->Release();
    FILE* f = nullptr;
    if (file && fopen_s(&f, file, "wb") == 0 && f) {
        BITMAPFILEHEADER h{};
        BITMAPINFOHEADER i{};
        i.biSize = sizeof(i), i.biWidth = static_cast<LONG>(d.Width), i.biHeight = -static_cast<LONG>(d.Height), i.biPlanes = 1, i.biBitCount = 32;
        h.bfType = 0x4D42, h.bfOffBits = sizeof(h) + sizeof(i), h.bfSize = h.bfOffBits + static_cast<DWORD>(dots.size() * 4);
        fwrite(&h, sizeof(h), 1, f), fwrite(&i, sizeof(i), 1, f), fwrite(dots.data(), 4, dots.size(), f);
        fclose(f);
    }
    return dots.empty() ? 0.0f : static_cast<float>(words) / static_cast<float>(dots.size());
}
}  // namespace

// SteamVR's files as a PC has them, in the test's own folder (LOCALAPPDATA leads there): this game's section with a binding chosen for the Index's
// controllers or none, that binding's file in the workshop's folder ("": none there). gone: all of it away.
std::string g_steam;
void SteamFiles(bool chosen, const std::string& binding, bool gone = false) {
    const std::string at = g_steam, vrpath = at + "openvr\\openvrpaths.vrpath", settings = at + "config\\steamvr.vrsettings",
                      item = at + "steamapps\\workshop\\content\\250820\\424242\\1234_legacy.bin";
    for (const std::string& f : {vrpath, settings, item})
        DeleteFileA(f.c_str());
    const char* const folders[] = {"", "openvr", "config", "steamapps", "steamapps\\common", "steamapps\\common\\SteamVR", "steamapps\\workshop", "steamapps\\workshop\\content",
                                   "steamapps\\workshop\\content\\250820", "steamapps\\workshop\\content\\250820\\424242"};
    if (gone) {
        for (size_t i = std::size(folders); i-- > 0;)
            RemoveDirectoryA((at + folders[i]).c_str());
        return;
    }
    for (const char* f : folders)
        CreateDirectoryA((at + f).c_str(), nullptr);
    const auto write = [](const std::string& path, const std::string& text) { std::ofstream(path, std::ios::binary) << text; };
    std::string json;  // (its folders as JSON has them)
    for (const char c : at)
        json += c == '\\' ? std::string("\\\\") : std::string(1, c);
    write(vrpath, "{ \"config\" : [ \"" + json + "config\" ], \"runtime\" : [ \"" + json + "steamapps\\\\common\\\\SteamVR\" ] }");
    write(settings, std::string("{ \"steam.app.1238820\" : { \"fovScale\" : 65") + (chosen ? ", \"knuckles_250820_CurrentURL_openxr\" : \"vr-input-workshop://424242\"" : "") + " } }");
    if (!binding.empty())
        write(item, binding);
}

int main(int argc, char** argv) {
    char own[MAX_PATH];
    GetModuleFileNameA(nullptr, own, MAX_PATH);
    const std::string beside = std::string(own).substr(0, std::string(own).find_last_of('\\') + 1);
    SetEnvironmentVariableA("XR_RUNTIME_JSON", (beside + "pretendxr.json").c_str());
    g_pretend.name = L"Local\\bf3vr_buzz_test" + std::to_wstring(GetCurrentProcessId());
    SetEnvironmentVariableW(pretendxr::kNameWord, g_pretend.name.c_str());  // (its own, never a running game's)
    // (buzzrun.cpp keeps the hint's count beside its program: the mod's DLL there, this one here. A player's own is never touched: this folder is a build's.)
    const std::string count = beside + "buzzhint.txt", kept = beside + "buzzhint.before_buzzxrtest.txt";
    MoveFileExA(count.c_str(), kept.c_str(), MOVEFILE_REPLACE_EXISTING);
    // (Nor are this PC's own SteamVR files looked at: none here till x5b.)
    g_steam = beside + "buzzxrtest_steam\\";
    SetEnvironmentVariableA("LOCALAPPDATA", g_steam.c_str());

    std::string code;
    for (const std::string& at : {std::string("src/input.cpp"), beside + "..\\src\\input.cpp"}) {
        std::ifstream f(at, std::ios::binary);
        if (code.empty())
            code.assign(std::istreambuf_iterator<char>(f), {});
    }
    const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &g_pretend.device, nullptr, nullptr)))
        D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &g_pretend.device, nullptr, nullptr);

    // Every controller, its bindings the mod's own, and the shortest pulse its real motor is known (or taken) to give anything for: docs/research/vibration.md.
    struct Controller {
        const char* profile;
        Paths inputs;
        float least;
    };
    std::vector<Controller> all;
    const auto grips = [](Paths p, const xrprofiles::Grips& g) {
        for (const char* one : {"/user/hand/left/input/grip/pose", "/user/hand/right/input/grip/pose", g.leftSqueeze, g.rightSqueeze, g.leftTouch, g.rightTouch})
            if (one)
                p.push_back(one);
        return p;
    };
    const xrprofiles::Grips stick = {"/user/hand/left/input/squeeze/value", "/user/hand/right/input/squeeze/value", "/user/hand/left/input/thumbstick/touch",
                                     "/user/hand/right/input/thumbstick/touch"};
    all.push_back({"/interaction_profiles/oculus/touch_controller", grips(FromSource(code, "Suggest(\"/interaction_profiles/oculus/touch_controller\"", "true, true)"), stick), 50.0f});
    all.push_back({"/interaction_profiles/valve/index_controller", grips(FromSource(code, "Suggest(\"/interaction_profiles/valve/index_controller\"", "true, true)"), stick), 0.0f});
    all.push_back({"/interaction_profiles/valve/frame_controller", grips(FromSource(code, "std::vector<std::pair<XrAction, const char*>> frame = {", "const char* kFrame"), stick), 0.0f});
    bool read = true;
    for (const Controller& c : all)
        read = read && c.inputs.size() >= 15;
    for (const xrprofiles::Profile& p : xrprofiles::kProfiles) {
        Paths in;
        for (int i = 0; i < p.count; ++i)
            in.push_back(p.binding[i].path);
        const buzzplan::Pad pad = buzzplan::PadOf(p.path);
        all.push_back({p.path, grips(in, p.grips[0]), pad == buzzplan::kWand ? 20.0f : pad == buzzplan::kMotion || pad == buzzplan::kReverb ? 40.0f : 50.0f});
    }
    const Paths simple = {"/user/hand/right/input/aim/pose", "/user/hand/right/input/select/click", "/user/hand/left/input/grip/pose", "/user/hand/right/input/grip/pose"};
    all.push_back({"/interaction_profiles/khr/simple_controller", simple, 50.0f});
    if (!read) {
        Report("x0", false, "the Index's, the Touch's and the Frame's bindings not read from src/input.cpp (run it from the project folder)");
        return g_failed;
    }

    // ---- x1 ----
    for (const Controller& c : all) {
        HelloAgain();
        Start s;
        const bool began = s.Begin("VirtualDesktopXR", c.profile, c.inputs, c.least, "", "", false);
        const int sources = began ? (s.Count(s.haptics[0]) == 1) + (s.Count(s.haptics[1]) == 1) : 0;
        const int before = Newest();
        s.Hello();
        const int hello = Newest() - before;
        const bool felt = hello == 2 && At(before).felt && At(before + 1).felt && At(before).hand == 0 && At(before + 1).hand == 1 && At(before).amplitude >= 0.399f && At(before).amplitude <= 0.6f;
        Sleep(300);
        const int shot = Newest();
        s.Buzz(1, 0.78f, 0.029f, buzzplan::kShot);
        const bool shotFelt = Newest() == shot + 1 && At(shot).felt && At(shot).hand == 1 && At(shot).amplitude == 0.78f;
        const float shotMs = At(shot).seconds * 1000.0f;
        Sleep(300);
        const int tick = Newest();
        s.Buzz(0, 0.25f, 0.010f, buzzplan::kTick);
        const bool tickFelt = Newest() == tick + 1 && At(tick).felt && At(tick).hand == 0;
        const float tickMs = At(tick).seconds * 1000.0f;
        const bool known = c.least > 0.0f;  // (what its motor drops; not known: as asked, that's all that's looked at)
        const bool asAsked = std::fabs(shotMs - 29.0f) < 0.01f && std::fabs(tickMs - 10.0f) < 0.01f && At(tick).amplitude == 0.25f;
        const bool lines = Said(g_lines, "hello pulse in the left hand") && Said(g_lines, "hello pulse in the right hand") && Said(g_lines, "/user/hand/right/output/haptic") &&
                           Said(g_lines, "answered XR_SUCCESS") && Said(g_lines, c.profile);
        Report("x1", began && s.bound && s.vibration && s.missing.empty() && sources == 2 && felt && shotFelt && tickFelt && lines && (known || asAsked),
               "%-52s %2d inputs, %d hands' vibration bound; %d hello pulses; a 29 ms shot %.0f ms, a 10 ms tick %.0f ms: %s; the log's lines %d",
               c.profile, static_cast<int>(c.inputs.size()), sources, hello, shotMs, tickMs,
               known ? ("long enough " + std::to_string(felt && shotFelt && tickFelt) + " for a motor taken to drop all under " + std::to_string(static_cast<int>(c.least)) + " ms").c_str()
                     : asAsked ? "as asked (what its motor drops isn't known)" : "NOT as asked",
               lines);
        if (&c == &all[0])
            for (const std::string& l : g_lines)
                std::printf("          %s\n", l.c_str());
        s.End();
    }
    // ---- x2 ----
    {
        buzzrun::Read("buzzhello 0\nbuzzleast 0");
        Start s;
        const bool began = s.Begin("SteamVR/OpenXR", all[0].profile, all[0].inputs, 50.0f, "", "", false);
        const int before = Newest();
        s.Hello();
        const int hello = Newest() - before;
        s.Buzz(1, 0.78f, 0.029f, buzzplan::kShot);
        s.Buzz(0, 0.25f, 0.010f, buzzplan::kTick);
        Report("x2", began && hello == 0 && Newest() == before + 2 && !At(before).felt && !At(before + 1).felt && At(before + 1).amplitude == 0.25f,
               "as before (\"buzzhello 0\", \"buzzleast 0\") on a Quest's motor: %d hello pulses, a 29 ms shot felt %d, a 10 ms tick felt %d", hello, At(before).felt, At(before + 1).felt);
        s.End();
        buzzrun::Read("");
    }
    // ---- x3 ----
    {
        int bad = 0;
        std::string worst;
        for (const std::string& path : all[0].inputs) {
            HelloAgain();
            Start s;
            const bool began = s.Begin("Another OpenXR runtime", all[0].profile, all[0].inputs, 50.0f, path, "", false);
            const int before = Newest();
            s.Hello();
            const bool ok = began && s.bound && s.vibration && s.touch && s.missing.size() == 1 && s.missing[0] == path && s.Count(s.haptics[0]) == 1 && s.Count(s.haptics[1]) == 1 && Newest() == before + 2;
            if (!ok && worst.empty())
                worst = path + ": " + std::to_string(s.missing.size()) + " missing, vibration " + std::to_string(s.vibration) + ", the touch " + std::to_string(s.touch);
            bad += !ok;
            s.End();
        }
        Report("x3", bad == 0, "one path of the Touch's %d refused, each in turn: %d lost more than that one, or the vibration%s%s", static_cast<int>(all[0].inputs.size()), bad,
               worst.empty() ? "" : "; ", worst.c_str());
        // The vibration refused: the bindings as they always were without it, nothing of them lost.
        Start s;
        const bool began = s.Begin("Another OpenXR runtime", all[0].profile, all[0].inputs, 50.0f, "/user/hand/left/output/haptic;/user/hand/right/output/haptic", "", false);
        Report("x3b", began && s.bound && s.buzzes == 0 && s.missing.empty() && s.touch, "the vibration itself refused: every input in as ever (%d missing), no vibration %d, the touch %d",
               static_cast<int>(s.missing.size()), s.buzzes == 0, s.touch);
        s.End();
        // One hand's refused: the other's all the same.
        int kept = 0;
        std::string how;
        for (int refused = 0; refused < 2; ++refused) {
            Start one;
            const bool up = one.Begin("Another OpenXR runtime", all[0].profile, all[0].inputs, 50.0f, refused ? "/user/hand/right/output/haptic" : "/user/hand/left/output/haptic", "", false);
            const int before = Newest();
            one.Buzz(0, 0.5f, 0.030f, buzzplan::kTick), one.Buzz(1, 0.5f, 0.030f, buzzplan::kTick);
            const bool ok = up && one.bound && one.buzzes == (refused ? 1 : 2) && one.missing.empty() && one.touch && one.Count(one.haptics[1 - refused]) == 1 &&
                            Newest() == before + 1 && At(before).hand == 1 - refused && At(before).felt;
            kept += ok;
            how += std::string(how.empty() ? "" : "; ") + (refused ? "the right's refused" : "the left's refused") + ": hands " + std::to_string(one.buzzes) + ", " +
                   std::to_string(one.missing.size()) + " inputs missing, the touch " + std::to_string(one.touch);
            one.End();
        }
        Report("x3c", kept == 2, "one hand's vibration refused: the other's kept %d of 2 (%s)", kept, how.c_str());
    }
    // ---- x4 ----
    {
        Start unknown;
        unknown.Begin("Another OpenXR runtime", all[5].profile, all[5].inputs, 50.0f, all[5].profile, "", false);
        const bool left = !unknown.bound && !unknown.vibration;
        unknown.End();
        // (The simple controller as input.cpp suggests it: with the grips and thumbs it hasn't got, which a runtime that looks refuses.)
        const Paths with = grips({"/user/hand/right/input/aim/pose", "/user/hand/right/input/select/click"}, stick);
        HelloAgain();
        Start s;
        const bool began = s.Begin("Another OpenXR runtime", "/interaction_profiles/khr/simple_controller", with, 50.0f,
                                   "/user/hand/left/input/squeeze/value;/user/hand/right/input/squeeze/value;/user/hand/left/input/thumbstick/touch;/user/hand/right/input/thumbstick/touch", "",
                                   false);
        const int before = Newest();
        s.Hello();
        Report("x4", left && began && s.bound && s.vibration && s.missing.size() == 4 && Newest() == before + 2,
               "a controller the runtime doesn't know left alone %d; the simple one: aim, fire and the grips' places in, its vibration %d, without %d inputs it hasn't got", left, s.vibration,
               static_cast<int>(s.missing.size()));
        s.End();
    }
    // ---- x5 ----
    {
        HelloAgain();
        Start today;
        bool began = today.Begin("SteamVR/OpenXR", all[2].profile, all[2].inputs, 20.0f, "", "", true);
        const int before = Newest();
        today.Hello();
        const bool quiet = began && Newest() == before + 2 && g_launch.empty() && Said(g_lines, "SteamVR names no source for a vibration") && Said(g_lines, "no source named") && Said(g_lines, "isn't known") &&
                           !Said(g_lines, "old binding") && !buzzpanel::Layer(today.session, today.head, g_pretend.device);
        today.End();
        Start old;
        began = old.Begin("SteamVR/OpenXR", all[0].profile, all[0].inputs, 50.0f, "",
                          "/user/hand/right/input/squeeze/value;/user/hand/left/output/haptic;/user/hand/right/output/haptic", true);
        const bool said = began && Said(g_lines, "old binding") && g_launch.size() == 1 && g_launch[0].find(buzzplan::kHintTodo) != std::string::npos && Said(g_lines, "said in the headset for");
        const auto* layer = buzzpanel::Layer(old.session, old.head, g_pretend.device);
        const float words = layer ? PanelPicture(*reinterpret_cast<const XrCompositionLayerQuad*>(layer), argc > 1 ? argv[1] : nullptr) : 0.0f;
        XrFrameState fs{XR_TYPE_FRAME_STATE};
        XrFrameWaitInfo fwi{XR_TYPE_FRAME_WAIT_INFO};
        XrFrameBeginInfo fbi{XR_TYPE_FRAME_BEGIN_INFO};
        xrWaitFrame(old.session, &fwi, &fs);
        xrBeginFrame(old.session, &fbi);
        XrFrameEndInfo fei{XR_TYPE_FRAME_END_INFO};
        fei.displayTime = fs.predictedDisplayTime;
        fei.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        fei.layerCount = layer ? 1 : 0;
        fei.layers = &layer;
        const bool handed = XR_SUCCEEDED(xrEndFrame(old.session, &fei));
        const bool still = buzzpanel::Layer(old.session, old.head, g_pretend.device) == layer;
        for (const std::string& l : g_lines)
            std::printf("          %s\n", l.c_str());
        old.End();
        Report("x5", quiet && said && layer && words > 0.01f && words < 0.3f && handed && still,
               "SteamVR's silence about an output: a binding of today no hint %d; one saved before the vibration: said in the log, the launch report and the headset %d (its panel %s, %.1f%% of it "
               "words, handed over %d)",
               quiet, said, layer ? "made" : "not made", words * 100.0f, handed);
    }
    // ---- x5b ----
    {
        const std::string gameplay = "{ \"bindings\" : { \"/actions/gameplay\" : { \"sources\" : [ { \"path\" : \"/user/hand/right/input/trigger\" } ]",
                          haptics = ", \"haptics\" : [ { \"output\" : \"/actions/gameplay/out/haptic_left\", \"path\" : \"/user/hand/left/output/haptic\" }, "
                                    "{ \"output\" : \"/actions/gameplay/out/haptic_right\", \"path\" : \"/user/hand/right/output/haptic\" } ]";
        struct {
            const char* what;
            bool chosen;
            std::string file;      // the binding's own ("": not there)
            const char* unbound;   // the inputs SteamVR then leaves unbound
            float vibration;
            bool hint, launch;
            const char* said;
        } const k[] = {{"without it", true, gameplay + " } } }", "", 1.0f, true, true, "without the vibration"},
                       {"with it", true, gameplay + haptics + " } } }", "/user/hand/right/input/squeeze/value", 1.0f, false, false, "the vibration in it"},
                       {"unreadable", true, "", "", 1.0f, false, true, "its vibration isn't known"},
                       {"the default", false, "", "", 1.0f, false, false, "the mod's default"},
                       {"without it, vibration=0", true, gameplay + " } } }", "", 0.0f, false, false, "without the vibration"}};
        int bad = 0;
        std::string how;
        for (const auto& c : k) {
            SteamFiles(c.chosen, c.file);
            DeleteFileA(count.c_str());
            buzzrun::SetVibration(c.vibration);
            buzzrun::Read("buzzhint 0"), HelloAgain();
            Start s;
            const bool began = s.Begin("SteamVR/OpenXR", all[1].profile, all[1].inputs, 10.0f, "", c.unbound, true);
            const bool hinted = buzzpanel::Layer(s.session, s.head, g_pretend.device) != nullptr;
            const bool ok = began && hinted == c.hint && g_launch.size() == (c.launch ? 1u : 0u) && Said(g_lines, c.said) && !Said(g_lines, "should be too");
            bad += !ok;
            how += std::string(how.empty() ? "" : "; ") + c.what + ": the hint " + std::to_string(hinted) + ", " + std::to_string(g_launch.size()) + " in the launch log" + (ok ? "" : " (WRONG)");
            if (&c == &k[2])
                for (const std::string& l : g_launch)
                    std::printf("          LAUNCH: %s\n", l.c_str());
            for (const std::string& l : g_lines)
                if (!ok || &c == &k[0])
                    std::printf("          %s\n", l.c_str());
            s.End();
        }
        buzzrun::SetVibration(1.0f);
        SteamFiles(false, "", true);
        Report("x5b", bad == 0, "a player's own binding by SteamVR's files: %s", how.c_str());
    }
    // ---- x6 ----
    {
        HelloAgain();
        buzzrun::SetVibration(0.5f);
        Start s;
        s.Begin("Oculus", all[0].profile, all[0].inputs, 50.0f, "", "", false);
        int before = Newest();
        s.Buzz(1, 0.8f, 0.055f, buzzplan::kShot);
        const bool half = Newest() == before + 1 && At(before).amplitude == 0.4f && At(before).seconds > 0.0549f && At(before).hertz == 0.0f;
        s.End();
        buzzrun::SetVibration(0.0f);
        HelloAgain();
        Start none;
        none.Begin("Oculus", all[0].profile, all[0].inputs, 50.0f, "", "", false);
        before = Newest();
        none.Hello();
        none.Buzz(0, 1.0f, 0.1f, buzzplan::kTick), none.Buzz(1, 1.0f, 0.1f, buzzplan::kShot);
        Report("x6", half && Newest() == before, "vibration=0.5: a 0.80 shot at half %d; vibration=0: %d pulses, the hello among them", half, Newest() - before);
        none.End();
    }
    DeleteFileA(count.c_str());
    MoveFileExA(kept.c_str(), count.c_str(), MOVEFILE_REPLACE_EXISTING);
    std::printf("buzzxrtest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
