// Checks the bench's simulated headset (tools/simxr, issue #25) without the game: the script's reading and its movement (simtrack.h), then simxr.dll
// itself through the very OpenXR loader the mod uses, as the mod calls it: the session's states, frames at 72 Hz, the hands where the script puts them,
// a squeeze, a tap, tracking lost, the headset taken off, a buzz, a recenter, an eye's picture saved and read back, calls out of order refused.
// No SteamVR and no headset: XR_RUNTIME_JSON names the runtime built beside this program, for this process alone.
// The exit code is the failures.

#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D11
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <d3d11.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/inputrec.h"
#include "simxr/simtrack.h"

namespace {

int g_failed = 0, g_checks = 0;
void Check(bool ok, const char* what, const char* format = "", ...) {
    ++g_checks;
    g_failed += !ok;
    printf("%s %s", ok ? "ok  " : "FAIL", what);
    if (*format) {
        printf(": ");
        va_list args;
        va_start(args, format);
        vprintf(format, args);
        va_end(args);
    }
    printf("\n");
}
bool Near(float a, float b, float by = 0.002f) { return std::fabs(a - b) <= by; }

void Script() {
    using namespace simtrack;
    std::vector<Step> s;
    std::string why;
    Check(Parse("# nothing\n\n0 left 0.1 0.2 -0.3\r\n+0.5 right squeeze 1 over 0.2\n+0.5 right a tap\n2 save shot_1\n", s, why) && s.size() == 5 &&
              s[0].what == Do::kPose && s[0].part == kLeft && !s[0].turned && s[1].name == "squeeze/value" && Near(static_cast<float>(s[1].at), 0.5f) &&
              Near(static_cast<float>(s[2].at), 1.0f) && s[3].value == 0 && Near(static_cast<float>(s[3].at), 1.15f) && s[4].name == "shot_1",
          "a script read");
    Check(std::fabs(Length(s) - 2.0) < 1e-9, "its length");
    const char* const bad[] = {"left 0 0 0",       "0",                  "0 left",          "0 left 1 2",      "0 left grab 1",   "0 head trigger 1",
                               "0 left trigger 2", "0 left trigger nan", "0 save ..\\x",    "0 save a/b",      "1 say a\n0 say b", "0 left 0 0 0 over x",
                               "0 headset maybe",  "0 left stick 1",     "0 left lost now", "0 left 0 0 zero", "-1 say x",        "0 left a tap 0"};
    int refused = 0;
    for (const char* b : bad) {
        std::vector<Step> none(1);
        why.clear();
        const bool no = !Parse(b, none, why) && none.empty() && why.rfind("line ", 0) == 0;
        refused += no;
        if (!no)
            printf("     taken: %s\n", b);
    }
    Check(refused == static_cast<int>(std::size(bad)), "what isn't a script refused, its line named", "%d of %zu", refused, std::size(bad));

    const Vec ahead{0, 0, -1};
    const Vec left = Turn(FromAngles(90, 0, 0), ahead), up = Turn(FromAngles(0, 90, 0), ahead), tipped = Turn(FromAngles(0, 0, 90), {0, 1, 0});
    Check(Near(left.x, -1) && Near(up.y, 1) && Near(tipped.x, -1), "yaw + to the left, pitch + up, roll + tips to the left");
    const Pose a{FromAngles(30, 20, 10), {1, 2, 3}}, back = Inverse(a) * a;
    Check(Near(back.p.x, 0) && Near(back.p.y, 0) && Near(back.p.z, 0) && Apart(back.q, {}) < 0.1f, "a pose and its inverse");
    const Vec spin = Spin(FromAngles(0, 0, 0), FromAngles(9, 0, 0), 0.1f);
    Check(Near(spin.y, 90 * kDegree, 0.01f) && Near(spin.x, 0) && Near(spin.z, 0), "a turn's speed", "%.3f rad/s", spin.y);

    World w;
    Parse("0 right 0.2 0 -0.5 10 0 0 over 1\n0 right trigger 1 over 1\n", s, why);
    for (const Step& step : s)
        w.Apply(step, 5.0);
    const Pose begun = w.At(kRight, 5.0), half = w.At(kRight, 5.5), done = w.At(kRight, 7.0);
    Check(Near(begun.p.x, kRest[1].x) && Near(half.p.y, -0.225f) && Near(done.p.z, -0.5f) && Near(Apart(half.q, {}), 5, 0.1f) && Near(w.Control(1, "trigger/value", 5.5), 0.5f),
          "a hand moved over a second: where it was, half way, there");
    float most = 0, last = w.At(kRight, 5.0).p.y;
    for (int i = 1; i <= 100; ++i) {
        const float y = w.At(kRight, 5.0 + i / 100.0).p.y;
        most = std::max(most, y - last);
        last = y;
    }
    Check(most < 0.45f / 100 * 1.6f, "no jump on its way", "%.1f mm at most in 10 ms", most * 1000);
    Parse("0 right 0 0 0", s, why);
    w.Apply(s[0], 5.5);
    Check(Near(w.At(kRight, 5.5).p.y, half.p.y) == false && Near(w.At(kRight, 5.5).p.y, 0), "a move with no time is there at once");
    Parse("0 head 1 0 0 90 0 0\n0 recenter\n", s, why);
    for (const Step& step : s)
        w.Apply(step, 8.0);
    const Pose head = w.At(kHead, 8.0), hand = w.At(kRight, 8.0);
    // The room's 0 0 0 was a metre to the left of a head now looking left: ahead of it.
    Check(Near(head.p.x, 0) && Near(head.p.z, 0) && Apart(head.q, {}) < 0.1f && Near(hand.p.z, -1) && Near(hand.p.x, 0), "a recenter: the head at 0 0 0, the room moved",
          "the hand at %.2f %.2f %.2f", hand.p.x, hand.p.y, hand.p.z);
}

// A recording (src/inputrec.h) of a hand going round and a button, played back: where it was at each frame, its speed steady between them.
void Recording() {
    using namespace simtrack;
    float worstTurn = 0;
    for (int i = 0; i < 2000; ++i) {
        const float yaw = std::fmod(i * 37.0f, 360.0f) - 180, pitch = std::fmod(i * 11.0f, 178.0f) - 89, roll = std::fmod(i * 71.0f, 360.0f) - 180;
        const Quat q = FromAngles(yaw, pitch, roll);
        const float in[4] = {q.x, q.y, q.z, q.w};
        float y, p, r;
        inputrec::Angles(in, y, p, r);
        worstTurn = std::max(worstTurn, Apart(q, FromAngles(y, p, r)));
    }
    Check(worstTurn < 0.2f, "a turn written as angles and back", "%.3f degrees at worst", worstTurn);
    const Quat aim = FromAngles(20, -30, 40), grip = aim * Quat{0.5f, 0, 0, 0.8660254f};
    const float g[4] = {grip.x, grip.y, grip.z, grip.w};
    float a[4];
    inputrec::AimOfGrip(g, a);
    Check(Apart(Quat{a[0], a[1], a[2], a[3]}, aim) < 0.1f, "a grip's aim");

    inputrec::Writer writer;
    std::string text;
    auto hand = [](double t) { return Vec{0.3f * static_cast<float>(std::cos(t * 3)), 0.3f * static_cast<float>(std::sin(t * 3)), -0.4f}; };
    for (int i = 0; i <= 144; ++i) {
        inputrec::Frame f;
        f.at = 100 + i / 72.0;
        const Vec p = hand(i / 72.0);
        f.hand[1].p[0] = p.x, f.hand[1].p[1] = p.y, f.hand[1].p[2] = p.z;
        f.hand[0].tracked = i < 72;
        f.control[1][inputrec::kTrigger] = i >= 36 && i < 40 ? 1.0f : 0.0f;
        text += writer.Add(f);
        text += writer.Add(f);  // (a frame read twice: once)
    }
    std::vector<Step> steps;
    std::string why;
    const bool read = Parse(text, steps, why);
    Check(read && std::fabs(Length(steps) - 2) < 0.001, "a recording is a script", "%zu steps %s", steps.size(), why.c_str());
    World w;
    float off = 0, slow = 9, fast = 0;
    int pulled = 0;
    bool left[2] = {};
    size_t next = 0;
    for (int k = 4; k <= 190; ++k) {
        const double t = k / 100.0;
        for (; next < steps.size() && steps[next].at <= t + 0.05; ++next)
            w.Apply(steps[next], steps[next].at);
        const Vec d = w.At(kRight, t).p - hand(t);
        off = std::max(off, std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z));
        const Vec v = (w.At(kRight, t + 0.002).p - w.At(kRight, t - 0.002).p) * 250.0f;
        const float speed = std::sqrt(v.x * v.x + v.y * v.y);
        slow = std::min(slow, speed), fast = std::max(fast, speed);
        pulled += w.Control(1, "trigger/value", t) > 0.5f;
        left[k > 100] = w.Seen(0);
    }
    Check(off < 0.001f && slow > 0.85f && fast < 0.95f, "played back where it was, at its own speed (0.9 m/s)", "%.2f mm off at most, %.2f to %.2f m/s", off * 1000, slow, fast);
    Check(pulled >= 4 && pulled <= 7 && !left[1], "the trigger's pull and the left hand lost");
}

std::wstring Folder() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring f = path;
    f.resize(f.find_last_of(L'\\') + 1);
    return f;
}

struct Rig {
    XrInstance instance = XR_NULL_HANDLE;
    XrSession session = XR_NULL_HANDLE;
    XrSpace room = XR_NULL_HANDLE, view = XR_NULL_HANDLE, grip[2] = {}, aim = XR_NULL_HANDLE;
    XrActionSet set = XR_NULL_HANDLE;
    XrAction hand = XR_NULL_HANDLE, point = XR_NULL_HANDLE, squeeze = XR_NULL_HANDLE, jump = XR_NULL_HANDLE, move = XR_NULL_HANDLE, buzz = XR_NULL_HANDLE;
    XrSwapchain chain = XR_NULL_HANDLE;
    std::vector<XrSwapchainImageD3D11KHR> images;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    XrSessionState state = XR_SESSION_STATE_UNKNOWN;
    bool running = false, asked = false;
    int recenters = 0, jumps = 0;
    bool jumpWas = false;
    XrTime display = 0;
    XrResult synced = XR_SUCCESS;

    XrPath Path(const char* text) {
        XrPath p = XR_NULL_PATH;
        xrStringToPath(instance, text, &p);
        return p;
    }
    XrAction Make(XrActionType type, const char* name, bool hands = false) {
        XrActionCreateInfo ci{XR_TYPE_ACTION_CREATE_INFO};
        ci.actionType = type;
        strcpy_s(ci.actionName, name);
        strcpy_s(ci.localizedActionName, name);
        const XrPath both[2] = {Path("/user/hand/left"), Path("/user/hand/right")};
        if (hands)
            ci.countSubactionPaths = 2, ci.subactionPaths = both;
        XrAction a = XR_NULL_HANDLE;
        xrCreateAction(set, &ci, &a);
        return a;
    }
    // One frame as the mod makes it; the eyes' picture one colour.
    void Frame() {
        XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
        while (xrPollEvent(instance, &e) == XR_SUCCESS) {
            if (e.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
                state = reinterpret_cast<XrEventDataSessionStateChanged*>(&e)->state;
                if (state == XR_SESSION_STATE_READY) {
                    XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO};
                    bi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                    running = XR_SUCCEEDED(xrBeginSession(session, &bi));
                }
            } else if (e.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) {
                ++recenters;
            }
            e = {XR_TYPE_EVENT_DATA_BUFFER};
        }
        if (!running)
            return;
        XrFrameState fs{XR_TYPE_FRAME_STATE};
        xrWaitFrame(session, nullptr, &fs);
        xrBeginFrame(session, nullptr);
        display = fs.predictedDisplayTime;
        asked = fs.shouldRender;
        XrActiveActionSet active{set, XR_NULL_PATH};
        XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
        sync.countActiveActionSets = 1, sync.activeActionSets = &active;
        synced = xrSyncActions(session, &sync);
        const bool down = Pressed(jump);
        jumps += down && !jumpWas;
        jumpWas = down;
        XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};
        end.displayTime = display;
        end.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
        XrCompositionLayerProjectionView pv[2] = {{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}, {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
        const XrCompositionLayerBaseHeader* layers[] = {reinterpret_cast<XrCompositionLayerBaseHeader*>(&layer)};
        if (asked) {
            uint32_t i = 0;
            xrAcquireSwapchainImage(chain, nullptr, &i);
            XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
            wi.timeout = XR_INFINITE_DURATION;
            xrWaitSwapchainImage(chain, &wi);
            D3D11_RENDER_TARGET_VIEW_DESC rd{};
            rd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            rd.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
            ID3D11RenderTargetView* rtv = nullptr;
            if (SUCCEEDED(device->CreateRenderTargetView(images[i].texture, &rd, &rtv))) {
                const float colour[4] = {1.0f, 0.5f, 0.0f, 1.0f};
                context->ClearRenderTargetView(rtv, colour);
                rtv->Release();
            }
            xrReleaseSwapchainImage(chain, nullptr);
            XrViewLocateInfo li{XR_TYPE_VIEW_LOCATE_INFO};
            li.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
            li.displayTime = display, li.space = room;
            XrViewState vs{XR_TYPE_VIEW_STATE};
            XrView v[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
            uint32_t n = 0;
            xrLocateViews(session, &li, &vs, 2, &n, v);
            for (int eye = 0; eye < 2; ++eye) {
                pv[eye].pose = v[eye].pose, pv[eye].fov = v[eye].fov;
                pv[eye].subImage.swapchain = chain;
                pv[eye].subImage.imageRect = {{0, 0}, {64, 32}};
            }
            layer.space = room, layer.viewCount = 2, layer.views = pv;
            end.layerCount = 1, end.layers = layers;
        }
        xrEndFrame(session, &end);
    }
    void Frames(int n) {
        for (int i = 0; i < n; ++i)
            Frame();
    }
    // A script sent and played out: until simxr.log says it's done.
    bool Play(const std::string& text) {
        const std::wstring at = Folder() + L"simxr.txt", part = at + L".part";
        {
            std::ofstream out(part, std::ios::binary | std::ios::trunc);
            out << text;
        }
        const size_t before = Said("script done");
        Sleep(20);  // (a new file time: the runtime tells a script from the last by it)
        MoveFileExW(part.c_str(), at.c_str(), MOVEFILE_REPLACE_EXISTING);
        for (int i = 0; i < 400; ++i) {
            Frame();
            if (Said("script done") > before)
                return true;
        }
        return false;
    }
    static std::string LogText() {
        std::ifstream in(Folder() + L"simxr.log", std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    }
    static size_t Said(const std::string& words) {
        const std::string text = LogText();
        size_t n = 0;
        for (size_t at = text.find(words); at != std::string::npos; at = text.find(words, at + 1))
            ++n;
        return n;
    }
    XrSpaceLocation Where(XrSpace space, XrSpaceVelocity* v = nullptr) {
        XrSpaceLocation l{XR_TYPE_SPACE_LOCATION};
        l.next = v;
        xrLocateSpace(space, room, display, &l);
        return l;
    }
    float Squeezed() {
        XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO};
        g.action = squeeze;
        XrActionStateFloat s{XR_TYPE_ACTION_STATE_FLOAT};
        return XR_SUCCEEDED(xrGetActionStateFloat(session, &g, &s)) && s.isActive ? s.currentState : -1.0f;
    }
    bool Pressed(XrAction a) {
        XrActionStateGetInfo g{XR_TYPE_ACTION_STATE_GET_INFO};
        g.action = a;
        XrActionStateBoolean s{XR_TYPE_ACTION_STATE_BOOLEAN};
        return XR_SUCCEEDED(xrGetActionStateBoolean(session, &g, &s)) && s.isActive && s.currentState;
    }
};

void Runtime() {
    DeleteFileW((Folder() + L"simxr.txt").c_str());
    SetEnvironmentVariableW(L"XR_RUNTIME_JSON", (Folder() + L"simxr.json").c_str());
    Rig r;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &r.device, nullptr, &r.context)) &&
        FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &r.device, nullptr, &r.context))) {
        Check(false, "a Direct3D 11 device");
        return;
    }
    const char* ext[] = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME};
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
    strcpy_s(ci.applicationInfo.applicationName, "simxrtest");
    ci.applicationInfo.apiVersion = XR_API_VERSION_1_0;
    ci.enabledExtensionCount = 1, ci.enabledExtensionNames = ext;
    XrResult made = xrCreateInstance(&ci, &r.instance);
    XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};
    if (XR_SUCCEEDED(made))
        xrGetInstanceProperties(r.instance, &props);
    Check(XR_SUCCEEDED(made) && std::strstr(props.runtimeName, "simulated"), "the loader loads it by XR_RUNTIME_JSON", "%d, %s", static_cast<int>(made), props.runtimeName);
    if (XR_FAILED(made))
        return;
    XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};
    si.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XrSystemId system = XR_NULL_SYSTEM_ID;
    xrGetSystem(r.instance, &si, &system);
    PFN_xrGetD3D11GraphicsRequirementsKHR requirements = nullptr;
    xrGetInstanceProcAddr(r.instance, "xrGetD3D11GraphicsRequirementsKHR", reinterpret_cast<PFN_xrVoidFunction*>(&requirements));
    XrGraphicsRequirementsD3D11KHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
    Check(requirements && XR_SUCCEEDED(requirements(r.instance, system, &req)), "the graphics card it wants");
    XrGraphicsBindingD3D11KHR gb{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
    gb.device = r.device;
    XrSessionCreateInfo sc{XR_TYPE_SESSION_CREATE_INFO};
    sc.next = &gb, sc.systemId = system;
    Check(XR_SUCCEEDED(xrCreateSession(r.instance, &sc, &r.session)), "a session");
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rs.poseInReferenceSpace.orientation.w = 1;
    rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    xrCreateReferenceSpace(r.session, &rs, &r.room);
    rs.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    xrCreateReferenceSpace(r.session, &rs, &r.view);

    XrActionSetCreateInfo as{XR_TYPE_ACTION_SET_CREATE_INFO};
    strcpy_s(as.actionSetName, "test");
    strcpy_s(as.localizedActionSetName, "Test");
    xrCreateActionSet(r.instance, &as, &r.set);
    r.hand = r.Make(XR_ACTION_TYPE_POSE_INPUT, "hand", true);
    r.point = r.Make(XR_ACTION_TYPE_POSE_INPUT, "aim");
    r.squeeze = r.Make(XR_ACTION_TYPE_FLOAT_INPUT, "squeeze");
    r.jump = r.Make(XR_ACTION_TYPE_BOOLEAN_INPUT, "jump");
    r.move = r.Make(XR_ACTION_TYPE_VECTOR2F_INPUT, "move");
    r.buzz = r.Make(XR_ACTION_TYPE_VIBRATION_OUTPUT, "buzz");
    auto suggest = [&](const char* profile, const char* jumpPath) {
        const XrActionSuggestedBinding b[] = {{r.hand, r.Path("/user/hand/left/input/grip/pose")},
                                              {r.hand, r.Path("/user/hand/right/input/grip/pose")},
                                              {r.point, r.Path("/user/hand/right/input/aim/pose")},
                                              {r.squeeze, r.Path("/user/hand/left/input/squeeze/value")},
                                              {r.jump, r.Path(jumpPath)},
                                              {r.move, r.Path("/user/hand/left/input/thumbstick")},
                                              {r.buzz, r.Path("/user/hand/left/output/haptic")}};
        XrInteractionProfileSuggestedBinding info{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
        info.interactionProfile = r.Path(profile);
        info.suggestedBindings = b, info.countSuggestedBindings = static_cast<uint32_t>(std::size(b));
        return xrSuggestInteractionProfileBindings(r.instance, &info);
    };
    const char* const touch = "/interaction_profiles/oculus/touch_controller";
    const XrResult index = suggest("/interaction_profiles/valve/index_controller", "/user/hand/right/input/a/click"),
                   wrongHand = suggest(touch, "/user/hand/left/input/a/click"), right = suggest(touch, "/user/hand/right/input/a/click");
    Check(index == XR_ERROR_PATH_UNSUPPORTED && wrongHand == XR_ERROR_PATH_UNSUPPORTED && right == XR_SUCCESS,
          "the Touch's bindings taken, another profile's and a button on the wrong hand turned down", "%d %d %d", static_cast<int>(index), static_cast<int>(wrongHand), static_cast<int>(right));
    XrSessionActionSetsAttachInfo at{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    at.countActionSets = 1, at.actionSets = &r.set;
    xrAttachSessionActionSets(r.session, &at);
    XrActionSpaceCreateInfo sp{XR_TYPE_ACTION_SPACE_CREATE_INFO};
    sp.poseInActionSpace.orientation.w = 1;
    sp.action = r.hand;
    sp.subactionPath = r.Path("/user/hand/left");
    xrCreateActionSpace(r.session, &sp, &r.grip[0]);
    sp.subactionPath = r.Path("/user/hand/right");
    xrCreateActionSpace(r.session, &sp, &r.grip[1]);
    sp.action = r.point, sp.subactionPath = XR_NULL_PATH;
    xrCreateActionSpace(r.session, &sp, &r.aim);
    XrSwapchainCreateInfo cc{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    cc.format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    cc.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
    cc.width = 64, cc.height = 32, cc.sampleCount = cc.faceCount = cc.arraySize = cc.mipCount = 1;
    xrCreateSwapchain(r.session, &cc, &r.chain);
    uint32_t n = 0;
    xrEnumerateSwapchainImages(r.chain, 0, &n, nullptr);
    r.images.assign(n, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
    xrEnumerateSwapchainImages(r.chain, n, &n, reinterpret_cast<XrSwapchainImageBaseHeader*>(r.images.data()));

    r.Frames(6);
    Check(r.state == XR_SESSION_STATE_FOCUSED && r.asked && r.synced == XR_SUCCESS, "focused within six frames, pictures asked for", "state %d", static_cast<int>(r.state));
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    const XrTime from = r.display;
    r.Frames(72);
    QueryPerformanceCounter(&b);
    const double took = static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(f.QuadPart), step = static_cast<double>(r.display - from) / 72e6;
    Check(took > 0.97 && took < 1.6, "72 frames in about a second", "%.3f s, %.2f ms apart by the display times", took, step);

    XrSpaceLocation l = r.Where(r.grip[0]);
    Check((l.locationFlags & XR_SPACE_LOCATION_POSITION_TRACKED_BIT) && Near(l.pose.position.x, -0.18f) && Near(l.pose.position.y, -0.45f), "the left hand at rest with no script");
    Check(r.Play("0 left -0.1 0.2 -0.5 over 0.2\n0 left squeeze 1\n0 right 0.2 0 -0.4 0 0 0\n0 right a tap\n0.3 say there\n"), "a script played");
    l = r.Where(r.grip[0]);
    Check(Near(l.pose.position.x, -0.1f) && Near(l.pose.position.y, 0.2f) && Near(l.pose.position.z, -0.5f) && Near(r.Squeezed(), 1), "the hand moved and squeezing");
    Check(r.jumps == 1 && !r.Pressed(r.jump), "a tap pressed once and let go");
    Check(Rig::Said("say: there") == 1, "its words in the log");
    const XrSpaceLocation grip = r.Where(r.grip[1]), aim = r.Where(r.aim);
    const simtrack::Quat gq{grip.pose.orientation.x, grip.pose.orientation.y, grip.pose.orientation.z, grip.pose.orientation.w},
        aq{aim.pose.orientation.x, aim.pose.orientation.y, aim.pose.orientation.z, aim.pose.orientation.w};
    Check(simtrack::Apart(aq, {}) < 0.1f && Near(simtrack::Apart(gq, aq), 60, 0.1f) && Near(grip.pose.position.x, 0.2f) && Near(aim.pose.position.z, -0.495f),
          "the aim straight ahead as asked, the grip tipped 60 degrees from it", "%.1f, the aim %.3f ahead", simtrack::Apart(gq, aq), -aim.pose.position.z);

    // A steady movement's speed: the middle of a metre in two seconds, eased: 0.75 m/s at its most.
    r.Play("0 left 0 0 0\n");
    {
        std::ofstream out(Folder() + L"simxr.txt", std::ios::binary | std::ios::trunc);
        out << "0 left 1 0 0 over 2\n";
    }
    float fastest = 0;
    for (int i = 0; i < 160; ++i) {
        r.Frame();
        XrSpaceVelocity v{XR_TYPE_SPACE_VELOCITY};
        r.Where(r.grip[0], &v);
        if (v.velocityFlags & XR_SPACE_VELOCITY_LINEAR_VALID_BIT)
            fastest = std::max(fastest, v.linearVelocity.x);
    }
    Check(Near(fastest, 0.75f, 0.02f), "a moving hand's speed", "%.3f m/s at most", fastest);

    XrHapticActionInfo hi{XR_TYPE_HAPTIC_ACTION_INFO};
    hi.action = r.buzz;
    XrHapticVibration hv{XR_TYPE_HAPTIC_VIBRATION};
    hv.amplitude = 0.5f, hv.duration = 20000000;
    Check(xrApplyHapticFeedback(r.session, &hi, reinterpret_cast<XrHapticBaseHeader*>(&hv)) == XR_SUCCESS && Rig::Said("buzz left 0.50 for 20 ms") == 1, "a buzz, in the log");
    r.Play("0 buzz refused\n");
    Check(xrApplyHapticFeedback(r.session, &hi, reinterpret_cast<XrHapticBaseHeader*>(&hv)) == XR_ERROR_RUNTIME_FAILURE, "a script's refused buzz");
    r.Play("0 buzz taken\n");
    Check(xrApplyHapticFeedback(r.session, &hi, reinterpret_cast<XrHapticBaseHeader*>(&hv)) == XR_SUCCESS, "and taken again");
    XrBoundSourcesForActionEnumerateInfo sources{XR_TYPE_BOUND_SOURCES_FOR_ACTION_ENUMERATE_INFO};
    sources.action = r.buzz;
    uint32_t named = 9;
    Check(xrEnumerateBoundSourcesForAction(r.session, &sources, 0, &named, nullptr) == XR_SUCCESS && named == 0, "a buzz's source not named, as by SteamVR");

    DeleteFileW((Folder() + L"simxrtest_left.bmp").c_str());
    DeleteFileW((Folder() + L"simxrtest_right.bmp").c_str());
    r.Play("0 save simxrtest\n");
    std::ifstream bmp(Folder() + L"simxrtest_right.bmp", std::ios::binary);
    const std::string picture((std::istreambuf_iterator<char>(bmp)), std::istreambuf_iterator<char>());
    const auto byte = [&](size_t i) { return i < picture.size() ? static_cast<unsigned char>(picture[i]) : 999; };
    Check(picture.size() == 54 + 64 * 3 * 32 && byte(54) == 0 && std::abs(byte(55) - 128) <= 1 && byte(56) == 255, "the right eye's picture as handed over", "%zu bytes, %d %d %d",
          picture.size(), byte(56), byte(55), byte(54));

    r.Play("0 left lost\n");
    Check(r.Where(r.grip[0]).locationFlags == 0 && r.Where(r.grip[1]).locationFlags != 0, "the left hand lost, the right still there");
    r.Play("0 left seen\n0 headset off\n");
    r.Frames(3);
    Check(r.state == XR_SESSION_STATE_SYNCHRONIZED && !r.asked && r.synced == XR_SESSION_NOT_FOCUSED && r.Squeezed() < 0 && r.Where(r.grip[0]).locationFlags == 0,
          "the headset taken off: no pictures, no controllers", "state %d", static_cast<int>(r.state));
    r.Play("0 headset on\n");
    r.Frames(3);
    Check(r.state == XR_SESSION_STATE_FOCUSED && r.asked && Near(r.Squeezed(), 1), "and back on", "state %d", static_cast<int>(r.state));
    r.Play("0 head 1 0 0 90 0 0\n0 recenter\n");
    r.Frames(2);
    const XrSpaceLocation head = r.Where(r.view);
    Check(r.recenters == 1 && Near(head.pose.position.x, 0) && Near(head.pose.orientation.y, 0), "the runtime's recenter told and done");
    r.Play("0 left nonsense 1\n");
    Check(Rig::Said("script NOT UNDERSTOOD, line 1") == 1, "a script it can't read said so");

    uint32_t i = 0;
    const size_t refusedBefore = Rig::Said("REFUSED");
    xrAcquireSwapchainImage(r.chain, nullptr, &i);
    const XrResult twice = xrAcquireSwapchainImage(r.chain, nullptr, &i), early = xrBeginFrame(r.session, nullptr);
    Check(twice == XR_ERROR_CALL_ORDER_INVALID && early == XR_ERROR_CALL_ORDER_INVALID && refusedBefore == 1 && Rig::Said("REFUSED") == 3,
          "calls out of order refused, and nothing above was but the wrong hand's button", "%zu before", refusedBefore);
    Check(XR_SUCCEEDED(xrDestroyInstance(r.instance)), "the instance destroyed");
    r.context->Release();
    r.device->Release();
    for (const wchar_t* f2 : {L"simxr.txt", L"simxrtest_left.bmp", L"simxrtest_right.bmp"})
        DeleteFileW((Folder() + f2).c_str());
}

// The network delay (simxr/netdelay.inl), the runtime loaded and its thread running: a datagram from this process to itself, sent both ways.
double Trip(SOCKET from, SOCKET to, const sockaddr_in& at, bool overlapped, char mark) {
    char out[4] = {mark, 'b', 'c', 'd'}, in[16] = {};
    WSABUF parts[2] = {{1, out}, {3, out + 1}};
    WSAOVERLAPPED o{};
    o.hEvent = WSACreateEvent();
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    DWORD sent = 0, flags = 0;
    const sockaddr* place = reinterpret_cast<const sockaddr*>(&at);
    bool ok = overlapped ? WSASendTo(from, parts, 2, nullptr, 0, place, sizeof(at), &o, nullptr) == 0 || WSAGetLastError() == WSA_IO_PENDING
                         : sendto(from, out, 4, 0, place, sizeof(at)) == 4;
    if (overlapped)
        ok = ok && WSAGetOverlappedResult(from, &o, &sent, TRUE, &flags) && sent == 4;
    WSACloseEvent(o.hEvent);
    const int got = recv(to, in, sizeof(in), 0);
    QueryPerformanceCounter(&b);
    return ok && got == 4 && in[0] == mark && in[3] == 'd' ? 1000.0 * (b.QuadPart - a.QuadPart) / f.QuadPart : -1;
}
void Delay() {
    WSADATA data;
    WSAStartup(MAKEWORD(2, 2), &data);
    const SOCKET from = WSASocketW(AF_INET, SOCK_DGRAM, IPPROTO_UDP, nullptr, 0, WSA_FLAG_OVERLAPPED), to = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int size = sizeof(at);
    DWORD wait = 2000;
    setsockopt(to, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&wait), sizeof(wait));
    bind(to, reinterpret_cast<sockaddr*>(&at), sizeof(at));
    getsockname(to, reinterpret_cast<sockaddr*>(&at), &size);
    const std::wstring file = Folder() + L"netdelay.txt";
    const double before[2] = {Trip(from, to, at, false, 'x'), Trip(from, to, at, true, 'y')};
    { std::ofstream(file) << 120; }
    Sleep(700);
    const double held[2] = {Trip(from, to, at, false, 'p'), Trip(from, to, at, true, 'q')};
    { std::ofstream(file) << 0; }
    Sleep(700);
    const double after[2] = {Trip(from, to, at, false, 'r'), Trip(from, to, at, true, 's')};
    DeleteFileW(file.c_str());
    const auto in = [](const double (&t)[2], double low, double high) { return t[0] >= low && t[0] < high && t[1] >= low && t[1] < high; };
    // (A busy machine may be late, never early.)
    Check(in(before, 0, 100) && in(held, 119, 1000) && in(after, 0, 100), "the game's packets held back 120 ms when asked, sent at once before and after",
          "plain and overlapped: %.1f %.1f, %.1f %.1f, %.1f %.1f ms", before[0], before[1], held[0], held[1], after[0], after[1]);
    closesocket(from);
    closesocket(to);
}

}  // namespace

int main() {
    Script();
    Recording();
    Runtime();
    Delay();
    printf("%d of %d failed\n", g_failed, g_checks);
    return g_failed;
}
