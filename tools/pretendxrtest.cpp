// The pretend headset (tools/pretendxr.cpp) through the real OpenXR loader, the calls the mod makes in the mod's order, no game and no SteamVR:
//   pretendxrtest [<pretendxr.json>]   (default: beside this program)
// 0 passed, 1 failed.

#include <windows.h>

#include <d3d11.h>

#define XR_USE_GRAPHICS_API_D3D11
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "pretendxr.h"

namespace {
int g_failed = 0, g_checks = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok)
        ++g_failed;
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}
double Seconds() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}
}  // namespace

int main(int argc, char** argv) {
    char own[MAX_PATH];
    GetModuleFileNameA(nullptr, own, MAX_PATH);
    std::string manifest = own;
    manifest = argc > 1 ? argv[1] : manifest.substr(0, manifest.find_last_of('\\') + 1) + "pretendxr.json";
    SetEnvironmentVariableA("XR_RUNTIME_JSON", manifest.c_str());
    const std::wstring ownBlock = L"Local\\bf3vr_pretend_test" + std::to_wstring(GetCurrentProcessId());
    SetEnvironmentVariableW(pretendxr::kNameWord, ownBlock.c_str());  // (its own, never a running game's)

    // ---- the instance ----
    uint32_t n = 0;
    xrEnumerateInstanceExtensionProperties(nullptr, 0, &n, nullptr);
    std::vector<XrExtensionProperties> have(n, {XR_TYPE_EXTENSION_PROPERTIES});
    xrEnumerateInstanceExtensionProperties(nullptr, n, &n, have.data());
    int wanted = 0;
    for (const XrExtensionProperties& e : have)
        wanted += !std::strcmp(e.extensionName, XR_KHR_D3D11_ENABLE_EXTENSION_NAME) || !std::strcmp(e.extensionName, "XR_VALVE_frame_controller_interaction");
    Check(wanted == 2, "the two extensions the mod needs, by the loader (which adds its own)");
    const char* extensions[] = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME, "XR_VALVE_frame_controller_interaction"};
    XrInstanceCreateInfo ici{XR_TYPE_INSTANCE_CREATE_INFO};
    strcpy_s(ici.applicationInfo.applicationName, "pretendxrtest");
    ici.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 34);
    ici.enabledExtensionCount = 2;
    ici.enabledExtensionNames = extensions;
    XrInstance instance = XR_NULL_HANDLE;
    const XrResult made = xrCreateInstance(&ici, &instance);
    char what[256];
    sprintf_s(what, "the instance made (%d)", static_cast<int>(made));
    Check(XR_SUCCEEDED(made), what);
    if (XR_FAILED(made))
        return 1;
    XrInstanceProperties ip{XR_TYPE_INSTANCE_PROPERTIES};
    xrGetInstanceProperties(instance, &ip);
    std::printf("      %s\n", ip.runtimeName);
    char text[XR_MAX_RESULT_STRING_SIZE];
    xrResultToString(instance, XR_SESSION_NOT_FOCUSED, text);
    Check(!std::strcmp(text, "XR_SESSION_NOT_FOCUSED"), "a result's name");
    XrSystemGetInfo sgi{XR_TYPE_SYSTEM_GET_INFO};
    sgi.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    XrSystemId system = 0;
    Check(XR_SUCCEEDED(xrGetSystem(instance, &sgi, &system)), "the headset found");

    // ---- the session, on a device of our own ----
    PFN_xrGetD3D11GraphicsRequirementsKHR requirements = nullptr;
    xrGetInstanceProcAddr(instance, "xrGetD3D11GraphicsRequirementsKHR", reinterpret_cast<PFN_xrVoidFunction*>(&requirements));
    XrGraphicsRequirementsD3D11KHR req{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
    Check(requirements && XR_SUCCEEDED(requirements(instance, system, &req)), "the graphics card it wants");
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &device, nullptr, &context)))
        D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &device, nullptr, &context);
    XrGraphicsBindingD3D11KHR binding{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
    binding.device = device;
    XrSessionCreateInfo sci{XR_TYPE_SESSION_CREATE_INFO};
    sci.next = &binding;
    sci.systemId = system;
    XrSession session = XR_NULL_HANDLE;
    Check(XR_SUCCEEDED(xrCreateSession(instance, &sci, &session)), "the session made");
    XrReferenceSpaceCreateInfo rci{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rci.poseInReferenceSpace.orientation.w = 1.0f;
    rci.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    XrSpace local = XR_NULL_HANDLE, view = XR_NULL_HANDLE;
    xrCreateReferenceSpace(session, &rci, &local);
    rci.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    xrCreateReferenceSpace(session, &rci, &view);

    // ---- the actions ----
    XrActionSetCreateInfo asi{XR_TYPE_ACTION_SET_CREATE_INFO};
    strcpy_s(asi.actionSetName, "set");
    strcpy_s(asi.localizedActionSetName, "set");
    XrActionSet set = XR_NULL_HANDLE;
    xrCreateActionSet(instance, &asi, &set);
    XrPath hands[2], profile;
    xrStringToPath(instance, "/user/hand/left", &hands[0]);
    xrStringToPath(instance, "/user/hand/right", &hands[1]);
    xrStringToPath(instance, "/interaction_profiles/valve/frame_controller", &profile);
    const auto action = [&](XrActionType type, const char* name, bool perHand) {
        XrActionCreateInfo aci{XR_TYPE_ACTION_CREATE_INFO};
        aci.actionType = type;
        strcpy_s(aci.actionName, name);
        strcpy_s(aci.localizedActionName, name);
        if (perHand)
            aci.countSubactionPaths = 2, aci.subactionPaths = hands;
        XrAction a = XR_NULL_HANDLE;
        xrCreateAction(set, &aci, &a);
        return a;
    };
    const XrAction hand = action(XR_ACTION_TYPE_POSE_INPUT, "hand", true), fire = action(XR_ACTION_TYPE_FLOAT_INPUT, "fire", false),
                   squeeze = action(XR_ACTION_TYPE_FLOAT_INPUT, "squeeze", false), move = action(XR_ACTION_TYPE_VECTOR2F_INPUT, "move", false),
                   use = action(XR_ACTION_TYPE_BOOLEAN_INPUT, "use", false);
    const auto bind = [&](XrAction a, const char* path) {
        XrActionSuggestedBinding b{a, XR_NULL_PATH};
        xrStringToPath(instance, path, &b.binding);
        return b;
    };
    const XrActionSuggestedBinding bindings[] = {bind(hand, "/user/hand/left/input/grip/pose"),      bind(hand, "/user/hand/right/input/grip/pose"),
                                                 bind(fire, "/user/hand/right/input/trigger/value"), bind(squeeze, "/user/hand/left/input/squeeze/value"),
                                                 bind(move, "/user/hand/left/input/thumbstick"),     bind(use, "/user/hand/right/input/y/click")};
    XrInteractionProfileSuggestedBinding sb{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
    sb.interactionProfile = profile;
    sb.suggestedBindings = bindings;
    sb.countSuggestedBindings = static_cast<uint32_t>(std::size(bindings));
    const XrResult bound = xrSuggestInteractionProfileBindings(instance, &sb);
    sprintf_s(what, "the Steam Frame's controllers bound (%d)", static_cast<int>(bound));
    Check(XR_SUCCEEDED(bound), what);
    XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
    attach.countActionSets = 1;
    attach.actionSets = &set;
    xrAttachSessionActionSets(session, &attach);
    XrSpace grips[2];
    for (int i = 0; i < 2; ++i) {
        XrActionSpaceCreateInfo asc{XR_TYPE_ACTION_SPACE_CREATE_INFO};
        asc.action = hand;
        asc.subactionPath = hands[i];
        asc.poseInActionSpace.orientation.w = 1.0f;
        xrCreateActionSpace(session, &asc, &grips[i]);
    }

    // ---- its picture's textures ----
    XrSwapchainCreateInfo swi{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    swi.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
    swi.format = 29;
    swi.sampleCount = swi.faceCount = swi.arraySize = swi.mipCount = 1;
    swi.width = swi.height = 2400;
    XrSwapchain chain = XR_NULL_HANDLE;
    const XrResult chained = xrCreateSwapchain(session, &swi, &chain);
    sprintf_s(what, "a 2400 x 2400 picture made in format 29 (%d)", static_cast<int>(chained));
    Check(XR_SUCCEEDED(chained), what);
    uint32_t images = 0;
    xrEnumerateSwapchainImages(chain, 0, &images, nullptr);
    std::vector<XrSwapchainImageD3D11KHR> textures(images, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
    xrEnumerateSwapchainImages(chain, images, &images, reinterpret_cast<XrSwapchainImageBaseHeader*>(textures.data()));
    Check(images == 3 && textures[0].texture && textures[2].texture, "three textures in it");

    // ---- frames ----
    const auto poll = [&] {
        XrEventDataBuffer e{XR_TYPE_EVENT_DATA_BUFFER};
        int state = 0;
        while (xrPollEvent(instance, &e) == XR_SUCCESS) {
            if (e.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
                state = reinterpret_cast<const XrEventDataSessionStateChanged*>(&e)->state;
            e = {XR_TYPE_EVENT_DATA_BUFFER};
        }
        return state;
    };
    Check(poll() == XR_SESSION_STATE_READY, "ready to begin");
    XrSessionBeginInfo sbi{XR_TYPE_SESSION_BEGIN_INFO};
    sbi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    xrBeginSession(session, &sbi);
    Check(poll() == XR_SESSION_STATE_SYNCHRONIZED, "asleep (synchronized) with nobody playing the player");
    XrFrameState fs{XR_TYPE_FRAME_STATE};
    const auto frame = [&] {
        XrFrameWaitInfo fwi{XR_TYPE_FRAME_WAIT_INFO};
        xrWaitFrame(session, &fwi, &fs);
        XrFrameBeginInfo fbi{XR_TYPE_FRAME_BEGIN_INFO};
        xrBeginFrame(session, &fbi);
        uint32_t index = 0;
        XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        xrAcquireSwapchainImage(chain, &ai, &index);
        XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wi.timeout = XR_INFINITE_DURATION;
        xrWaitSwapchainImage(chain, &wi);
        XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        xrReleaseSwapchainImage(chain, &ri);
        XrFrameEndInfo fei{XR_TYPE_FRAME_END_INFO};
        fei.displayTime = fs.predictedDisplayTime;
        fei.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        return xrEndFrame(session, &fei);
    };
    frame();
    const double began = Seconds();
    for (int i = 0; i < 72; ++i)
        frame();
    const double took = Seconds() - began;
    sprintf_s(what, "72 frames in %.3f s, nothing to draw for (shouldRender %d)", took, static_cast<int>(fs.shouldRender));
    Check(took > 0.97 && took < 1.08 && !fs.shouldRender, what);
    XrActiveActionSet active{set, XR_NULL_PATH};
    XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};
    sync.countActiveActionSets = 1;
    sync.activeActionSets = &active;
    Check(xrSyncActions(session, &sync) == XR_SESSION_NOT_FOCUSED, "no controllers while it sleeps");

    // ---- the pretend player ----
    HANDLE map = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, ownBlock.c_str());
    auto* b = map ? static_cast<pretendxr::Block*>(MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(pretendxr::Block))) : nullptr;
    Check(b && b->magic == pretendxr::kMagic && b->size == sizeof(*b) && b->frames >= 73, "its shared memory, the frames counted");
    if (b) {
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(&b->turn));
        b->state = 5;
        b->head.place[1] = 0.1f;
        b->head.turn[1] = std::sin(0.25f), b->head.turn[3] = std::cos(0.25f);  // half a radian to the left
        b->tracked[0] = b->tracked[1] = 1;
        b->grip[0].place[0] = -0.2f, b->grip[0].place[1] = -0.3f, b->grip[0].place[2] = -0.4f;
        b->grip[1].place[0] = 0.2f;
        b->linear[1][2] = -3.0f;
        b->trigger[1] = 0.75f;
        b->squeeze[0] = 1.0f;
        b->stick[0][1] = 0.5f;
        b->buttons[1] = pretendxr::kY;
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(&b->turn));
        Check(poll() == XR_SESSION_STATE_FOCUSED, "worn (focused)");
        frame();
        Check(fs.shouldRender == XR_TRUE && xrSyncActions(session, &sync) == XR_SUCCESS, "its pictures wanted, the controllers read");
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO};
        XrActionStateFloat f{XR_TYPE_ACTION_STATE_FLOAT};
        XrActionStateVector2f v{XR_TYPE_ACTION_STATE_VECTOR2F};
        XrActionStateBoolean y{XR_TYPE_ACTION_STATE_BOOLEAN};
        get.action = fire;
        xrGetActionStateFloat(session, &get, &f);
        bool right = f.isActive && f.currentState == 0.75f;
        get.action = squeeze;
        xrGetActionStateFloat(session, &get, &f);
        right = right && f.isActive && f.currentState == 1.0f;
        get.action = move;
        xrGetActionStateVector2f(session, &get, &v);
        right = right && v.isActive && v.currentState.y == 0.5f;
        get.action = use;
        xrGetActionStateBoolean(session, &get, &y);
        Check(right && y.isActive && y.currentState, "the trigger, the grip, the stick and Y as given");
        XrSpaceVelocity speed{XR_TYPE_SPACE_VELOCITY};
        XrSpaceLocation at{XR_TYPE_SPACE_LOCATION, &speed};
        xrLocateSpace(grips[0], local, fs.predictedDisplayTime, &at);
        const bool left = (at.locationFlags & XR_SPACE_LOCATION_POSITION_TRACKED_BIT) && std::fabs(at.pose.position.x + 0.2f) < 1e-5f && std::fabs(at.pose.position.z + 0.4f) < 1e-5f;
        xrLocateSpace(grips[1], local, fs.predictedDisplayTime, &at);
        Check(left && std::fabs(at.pose.position.x - 0.2f) < 1e-5f && std::fabs(speed.linearVelocity.z + 3.0f) < 1e-5f, "both hands where they are, the right's speed");
        XrViewLocateInfo vli{XR_TYPE_VIEW_LOCATE_INFO};
        vli.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        vli.displayTime = fs.predictedDisplayTime;
        vli.space = local;
        XrViewState vs{XR_TYPE_VIEW_STATE};
        XrView views[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
        uint32_t got = 0;
        xrLocateViews(session, &vli, &vs, 2, &got, views);
        // (Turned 0.5 radian to the left about y: the right eye goes ahead (-z) of the left one.)
        const float dx = views[1].pose.position.x - views[0].pose.position.x, dz = views[1].pose.position.z - views[0].pose.position.z;
        sprintf_s(what, "the eyes %.1f mm apart (%.1f %.1f), %.1f degrees to the left eye's outside", std::sqrt(dx * dx + dz * dz) * 1000.0f, dx * 1000.0f, dz * 1000.0f,
                  views[0].fov.angleLeft * 57.29578f);
        Check(got == 2 && std::fabs(std::sqrt(dx * dx + dz * dz) - 0.064f) < 1e-5f && dz < -0.02f && std::fabs(views[0].fov.angleLeft * 57.29578f + 59.3f) < 0.01f, what);
        b->state = 3;
        Check(poll() == XR_SESSION_STATE_SYNCHRONIZED, "taken off again");
        // The link lost, and VR made again from nothing, as the mod does with weapon.txt "relink 1" (xr_runtime.cpp DropSession, then its usual start).
        b->state = 5;
        poll();
        b->state = 7;
        Check(poll() == XR_SESSION_STATE_LOSS_PENDING, "the link lost: the session told so");
        b->state = 5;
        Check(poll() == 0, "  and nothing more, the headset back or not");
        const bool down = XR_SUCCEEDED(xrDestroySwapchain(chain)) && XR_SUCCEEDED(xrDestroySession(session)) && XR_SUCCEEDED(xrDestroyInstance(instance));
        instance = XR_NULL_HANDLE, session = XR_NULL_HANDLE;
        const bool again = XR_SUCCEEDED(xrCreateInstance(&ici, &instance)) && XR_SUCCEEDED(xrGetSystem(instance, &sgi, &system)) &&
                           XR_SUCCEEDED(xrGetInstanceProcAddr(instance, "xrGetD3D11GraphicsRequirementsKHR", reinterpret_cast<PFN_xrVoidFunction*>(&requirements))) &&
                           XR_SUCCEEDED(requirements(instance, system, &req)) && XR_SUCCEEDED(xrCreateSession(instance, &sci, &session));
        Check(down && again, "  taken down, and an instance and a session made again in the same program");
        // (The runtime library may have been let go of in between, and its memory with it.)
        HANDLE map2 = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, ownBlock.c_str());
        auto* b2 = map2 ? static_cast<pretendxr::Block*>(MapViewOfFile(map2, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(pretendxr::Block))) : nullptr;
        if (b2)
            b2->state = 5;
        const bool ready = poll() == XR_SESSION_STATE_READY && XR_SUCCEEDED(xrBeginSession(session, &sbi));
        Check(b2 && ready && poll() == XR_SESSION_STATE_FOCUSED, "  worn again (focused)");
    }
    std::printf("pretendxrtest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
