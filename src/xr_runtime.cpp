// OpenXR side of the mod. Two output modes:
//
// Theater: the game's finished frame is shown as a large quad floating in front of the player.
//
// Stereo (milestone 2): alternate-eye rendering. Each game frame is assigned to one eye in
// turn and submitted as that eye's projection view, together with the headset pose it was
// shown for. The other eye keeps showing its last image. Until the camera write lands
// (see camera.cpp) both eyes see the same viewpoint, so this exercises the pipeline only.

#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D11
#include <windows.h>
#include <d3d11_4.h>
#include <dxgi.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <psapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "aim.h"
#include "aimback.h"
#include "aimrules.h"
#include "ammo.h"
#include "buzzpanel.h"
#include "buzzrun.h"
#include "cabinown.h"
#include "cabinrun.h"
#include "footsteps.h"
#include "remotepose.h"
#include "fpbatch.h"
#include "gearsounds.h"
#include "ground.h"
#include "camera.h"
#include "cardplay_run.h"
#include "casings.h"
#include "charges.h"
#include "config.h"
#include "depth3d.h"
#include "edgefill.h"
#include "effects.h"
#include "finder.h"
#include "filmhint.h"
#include "filmrun.h"
#include "filmwatch.h"
#include "fullcamrun.h"
#include "fingerfollow.h"
#include "fov.h"
#include "bodies.h"
#include "god.h"
#include "gputime.h"
#include "gunmechrun.h"
#include "grenades.h"
#include "gripicon.h"
#include "gripicon_run.h"
#include "hands.h"
#include "headmove.h"
#include "headtest.h"
#include "hudgame.h"
#include "hzhint.h"
#include "input.h"
#include "inputrules.h"
#include "ladder.h"
#include "laserdot.h"
#include "leverfeelrun.h"
#include "lightmoverun.h"
#include "ownglow.h"
#include "pickupshine.h"
#include "launchreport.h"
#include "lensfitrun.h"
#include "lensround.h"
#include "fardetail.h"
#include "levelfixrun.h"
#include "stabkillrun.h"
#include "loadeye.h"
#include "log.h"
#include "markers.h"
#include "menuflat.h"
#include "flatlaser.h"
#include "menupointer.h"
#include "menustate.h"
#include "menuview.h"
#include "mountseat.h"
#include "offcentre.h"
#include "posebridge.h"
#include "suppresslog.h"
#include "posewire.h"
#include "rimshift.h"
#include "roofrun.h"
#include "togetherdraw.h"
#include "togetherpolicy.h"
#include "pad.h"
#include "novrbox.h"
#include "perfinfo.h"
#include "pickups.h"
#include "podrun.h"
#include "pouch.h"
#include "pronelimit.h"
#include "playerfix.h"
#include "relink.h"
#include "skin.h"
#include "sounds.h"
#include "overlay.h"
#include "sceneendsrun.h"
#include "sceneview.h"
#include "streamview.h"
#include "tankrun.h"
#include "tutorial_run.h"
#include "cardrun.h"
#include "scopeview.h"
#include "theaterplace.h"
#include "vanknockrun.h"
#include "views.h"
#include "vrmenu.h"
#include "wristdraw.h"
#include "walkturn.h"
#include "window.h"
#include "xr_runtime.h"
#include "xrcheck.h"
#include "xrpick.h"
#include "xrprofiles.h"
#include "spacechange.h"
#include "vrsettings_draw.h"

#include <atomic>

namespace {

constexpr float kPi = 3.14159265f;

struct Swapchain {
    XrSwapchain handle = XR_NULL_HANDLE;
    std::vector<XrSwapchainImageD3D11KHR> images;
};

// Index 0/1 are the eyes in stereo mode, 2 is the theater screen.
constexpr int kLeftEye = 0, kRightEye = 1, kTheater = 2;

XrInstance g_instance = XR_NULL_HANDLE;
XrSystemId g_system = XR_NULL_SYSTEM_ID;
XrSession g_session = XR_NULL_HANDLE;
XrSpace g_localSpace = XR_NULL_HANDLE;  // runtime's LOCAL origin, never moved
XrSpace g_space = XR_NULL_HANDLE;       // LOCAL shifted by recenter; all layers live here
XrSpace g_viewSpace = XR_NULL_HANDLE;   // the headset itself
Swapchain g_swapchains[3];
// Per-eye views: the picture with its edge carried outwards (edgefill.h), bigger than the back buffer; made once the headset's field is known.
Swapchain g_fillChain;
Swapchain g_hintChain;       // the line under a film's screen (filmhint.h), painted once
bool g_hintBroken = false;   // ... not to be had: no line
edgefill::Layout g_fillLayout;
bool g_fillActive = false;  // this frame's image is in it
bool g_fillBroken = false;  // it can't be done here: as before

ID3D11Device* g_device = nullptr;
UINT g_scWidth = 0, g_scHeight = 0;
DXGI_FORMAT g_scFormat = DXGI_FORMAT_UNKNOWN;
DXGI_FORMAT g_scSourceFormat = DXGI_FORMAT_UNKNOWN;

bool g_failed = false;
bool g_needsOffCentre = false;  // a headset whose pictures are drawn off-centre by its own field with no weapon.txt line (a Pimax: views.h OffCentreFrom)
// The session lost for good by xrWaitFrame's or xrBeginFrame's result, or xrPollEvent's (the session stopped: the only call then), with no loss
// event (XR_ERROR_SESSION_LOST or XR_ERROR_INSTANCE_LOST: SteamVR crashed, the headset's link gone; inputrules::SessionLoss): g_failed stays false
// then, so input::LetGo is told SessionLost(), never g_failed alone (a crouch-and-hold kept for a session able to come back stayed down with bf3 in
// front: the recheck of 76a4ba2, and with the session stopped the check of d4ec848).
inputrules::SessionLoss g_lostByResult;
static_assert(inputrules::kXrInstanceLost == XR_ERROR_INSTANCE_LOST && inputrules::kXrSessionLost == XR_ERROR_SESSION_LOST,
              "inputrules.h's lost results are openxr.h's");
bool SessionLost() {
    return g_failed || g_lostByResult.lost;
}
relink::State g_relink;                         // the session lost, and how it comes back (relink.h; weapon.txt "relink")
novr::Cause g_noVrCause = novr::Cause::kNone;  // why there is no VR session, as the last try left it (novr.h; weapon.txt "novrbox")
bool g_running = false;
bool g_resizePending = false;
bool g_recenterPending = true;
// The session's state as last told (HandleSessionState): focused, somebody is wearing the headset (the head replay never acts then).
XrSessionState g_sessionState = XR_SESSION_STATE_UNKNOWN;
// When a frame was last begun (RenderFrame: xrWaitFrame and xrBeginFrame both through; GetTickCount64 ms, 0 none yet): Page Up / Page Down ask it with
// the state (inputrules::SessionFocused), which a VR runtime gone without a word leaves at focused.
unsigned long long g_lastBegunMs = 0;
static_assert(inputrules::kSessionFocused == XR_SESSION_STATE_FOCUSED, "inputrules::SessionFocused's focused state is OpenXR's");

// Alternate-eye state: which eye the next game frame goes to, and the pose each eye was last shown for.
int g_nextEye = kLeftEye;
XrPosef g_eyePose[2] = {};
bool g_eyeValid[2] = {};
// The desktop window shows every game frame, so in stereo it would alternate between the eyes
// and fine detail flickers. The last left-eye frame is kept here and shown in place of each
// right-eye frame, once the right eye has gone to the headset.
ID3D11Texture2D* g_mirror = nullptr;
bool g_mirrorValid = false;
// Depth-3D eyes made while the headset is idle, for the desktop (PreviewDepth3D).
ID3D11Texture2D* g_previewEyes[2] = {};

// The eye poses located at each of the last few frames, the newest at g_poseNewest. The game draws
// each frame with the head pose its camera was handed some frames earlier; submitting the image
// with that pose lets the compositor correct for the latency. One frame was assumed; the picture
// doubling on head turns, more so at a lower frame rate, suggests more ([stereo] pose_lag, F11).
constexpr int kPoseHistory = 4;
XrPosef g_poseHistory[kPoseHistory][2] = {};
int g_poseNewest = 0;
int g_posesKept = 0;
// The same by their ids, as each is published with its turn (camera.h NoteDrawnView): the picture's own pose, found by its main view, not guessed.
constexpr uint32_t kPoseRing = 16;
XrPosef g_poseById[kPoseRing][2] = {};
uint32_t g_poseSeq = 0;  // the newest published
uint32_t g_drawnAge = 2;  // how many poses old the last named picture's was
// Pictures since the last log by how many poses old theirs was (1 to 4, more), and not named; how far pose_lag's guess was from the pose really drawn with.
uint32_t g_poseAges[6] = {}, g_poseUnnamed = 0, g_poseAgeChanges = 0;
double g_poseGuessOff = 0.0;
float g_poseGuessWorst = 0.0f;
ULONGLONG g_poseLogged = 0;

// Degrees between two orientations.
float AngleBetween(const XrQuaternionf& a, const XrQuaternionf& b) {
    const float dot = std::fabs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return 2.0f * std::acos(std::min(dot, 1.0f)) * 57.29578f;
}

bool g_aimingWithHand = false;
// The look yaw could be written last frame, so the stick's turn goes in with it (input.cpp).
bool g_turnDirect = false;
// The picture's body (BuildStereo) kept from before a recenter or a mode switch is stale: started again.
bool g_bodyStale = true;
// Together mode's flat screen (#93): placed straight ahead of the head each time it comes up (theaterplace.h), not at the last recenter's
// ahead. g_theaterAsk: place it at the next frame whose head is located; g_theaterPlaced: g_theaterPose holds (BuildTheater uses it).
bool g_theaterAsk = false;
bool g_theaterPlaced = false;
XrPosef g_theaterPose{{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -2.0f}};

// Yaw (turning left positive) and pitch (looking up positive) of where q points: (0, 0, -1) rotated by q.
void LookAngles(const XrQuaternionf& q, float& yaw, float& pitch) {
    float fx = -2.0f * (q.x * q.z + q.w * q.y);
    float fy = -2.0f * (q.y * q.z - q.w * q.x);
    float fz = -(1.0f - 2.0f * (q.x * q.x + q.y * q.y));
    yaw = std::atan2(-fx, -fz);
    pitch = std::asin(std::clamp(fy, -1.0f, 1.0f));
}

bool g_poseFilterFresh = true;  // FilterViews starts afresh

// Also restarts head tracking, so a mode switch or recenter doesn't jerk the view.
void ResetEyes() {
    g_poseFilterFresh = true;
    g_eyeValid[0] = g_eyeValid[1] = false;
    g_posesKept = 0;
    aim::Reset();
    g_bodyStale = true;
    streamview::Reset();
}
// F7: the game may render a frame later than we think, which swaps the eyes and turns depth inside out.
bool g_swapEyes = false;
// How the two eyes are made (Scroll Lock cycles): from each frame's picture and depth (both eyes
// every frame, depth3d.cpp); alternate eyes (each game frame for one eye: the picture doubled on
// head turns, more so at lower frame rates); mono (every frame to both eyes, flat: no doubling,
// which showed the alternating caused it); frozen (nothing new shown: the compositor held the
// picture still like a wall, so it handles each eye's pose); hybrid (each frame is rendered from
// one eye, alternately, and goes to that eye as it is; the other eye is made from it and its
// depth, so both eyes get every frame and only one of them has filled gaps at a time).
// Per-eye views (views.cpp): BF3 draws both eyes each frame, side by side; depth 3D and the
// others are the earlier ways, kept on Scroll Lock.
enum StereoTest { kTestViews, kTestDepth, kTestHybrid, kTestNone, kTestMono, kTestFreeze, kStereoTests };
int g_stereoTest = kTestViews;
// This frame's image holds both eyes, side by side, in the left eye's swapchain.
bool g_sideBySide = false;
// The game's loading screens whole in both eyes (loadeye.h; weapon.txt "loadeye 0/1", on by default). g_load: whether the frame at Present is one (LoadStep,
// once a Present, before it goes anywhere). g_loadPicture: the image in the left eye's swapchain went in as one, both eyes its middle half; set and
// cleared with g_sideBySide, where the image is, so an image shown again (the frozen view's) keeps the part of it each eye had.
std::atomic<bool> g_loadEye{loadeye::kOnByDefault};
loadeye::State g_load;
bool g_loadPicture = false;
// Where in the room it stands, still and level: straight ahead of the head as it faced at the first frame of it the headset asked for (again after a
// recenter), as a film's screen does. (The other pictures drawn without the head's turn stand where the hand last faced: g_viewTurnYaw.)
float g_loadYaw = 0.0f;
bool g_loadPlaced = false;

// The field of view (radians) the game really drew the last frame with: with per-eye views what
// views.cpp built them with (the render camera's pointer chain is lost then), otherwise what the
// camera module reads from the render view.
float DrawnFov() {
    float eyes = views::RenderedFov();
    return eyes > 0.0f ? eyes : camera::RenderedFov();
}
// The picture's turn each frame (BuildStereo): with the look yaw written or steered by the mouse, or following
// the game's camera from the yaw the last picture took out of it.
enum ViewMode { kViewLook, kViewFollow };

// A picture the game drew without the head's turn in its camera (camera::TakeTurned none: the
// cutscenes of The Great Destroyer, as Kovac walks in; the viewlog showed no camera turned there
// for 20 s at a time) was still handed over as seen from the head, so the headset moved it the wrong
// way as the head turned (the user, 2026-10-31: "if I move it to the left, it goes to the right").
// It's handed over as seen from where it was drawn instead: the room yaw the game's camera stands
// for (the hand's yaw the view turn would have taken out, g_viewTurnYaw), level. The headset then
// keeps it still in the room and the head looks about it, the right way round.
bool g_viewTurnOn = false;
float g_viewTurnYaw = 0.0f;
bool g_unturnedLogged = false;
// A scripted camera (a cutscene's or a ride's, its rows' w lanes filled: the opening drive of Comrades) is
// turned to the head about its own yaw (camera.cpp), so its picture is handed over seen from the head like the
// player's own: no edges show as the head turns (the user, 2026-11-01: "without having to ruin the resolution").
// Turned or not, the game's camera is still the game's: g_cutscene, either kind of picture three in a row, keeps
// the look angles alone and the free hands off, as the unturned picture alone did.
bool g_scriptedLogged = false;
bool g_cutscene = false;
bool g_sceneRaw = false;  // this picture's own evidence of a scene (no head's turn, or a scripted view), before the flag's 3-picture run
// The scenes (sceneview.h): a scripted scene's forward shown where the head faced as it began, its number in every view turn (the view builder
// takes the straight ahead at a scene's first scripted camera); a new one after a second of play, and at every recenter.
sceneview::Scenes g_scenes;
unsigned g_sceneNumber = 1;

bool Check(XrResult result, const char* what) {
    if (XR_SUCCEEDED(result))
        return true;
    char name[XR_MAX_RESULT_STRING_SIZE] = "?";
    if (g_instance)
        xrResultToString(g_instance, result, name);
    else if (const char* known = xrcheck::ResultName(static_cast<int>(result)))  // (no instance to ask: xrCreateInstance's own failure said "?")
        strcpy_s(name, known);
    Log("%s failed: %s (%d)", what, name, static_cast<int>(result));
    return false;
}

// The OpenXR runtime and the API layers the loader will take, checked before it takes them and again after it failed (xrcheck.h): what's
// wrong said in the launch report and the log in plain words, with the one thing to do (a player's report, 2026-12-03: "xrCreateInstance
// failed: ? (-32)" every 5 s, nothing more; the owner: "Make the mod check itself"). The loader's own lines about them go into the log too.
struct RuntimeCheck {
    bool done = false;              // the check before the loader's first start
    std::wstring manifest;          // the runtime's manifest the loader takes
    xrcheck::Runtime kind = xrcheck::Runtime::kOther;
    bool runtimeTested = false;     // its library test-loaded
    bool layersTested = false;      // the layers' libraries test-loaded
    std::string todo;               // the one thing to do about it (the box on the monitor, novr.h)
    std::string problem;            // what stops the runtime, for the launch report's step 3 (empty: nothing found)
    bool notReady = false;          // the last start's -51 was the runtime's own answer (loaded, not ready yet), not the loader's
    size_t loaderTold = 0;          // the loader's last story in the log (a hash): the same isn't told again every 5 s
    std::vector<xrcheck::Layer> layers;
} g_xrCheck;

std::wstring SteamVr32Manifest();

// A runtime's finding that stops it: a LAUNCH PROBLEM line, and step 3's reason.
void TellRuntimeProblem(const xrcheck::Finding& f) {
    launchreport::Warn("%s (%s) can't work in this game: %s. What to do: %s", xrcheck::RuntimeName(g_xrCheck.kind), f.name.c_str(), f.what.c_str(),
                       f.todo.c_str());
    g_xrCheck.problem = std::string(xrcheck::RuntimeName(g_xrCheck.kind)) + " can't work: " + f.what;
    g_xrCheck.todo = f.todo;
}

// VDXR asked for (Start BF3 VR (VDXR).bat) can't load on this PC, by a reason the check found or the loader's own (-51: it couldn't load it at
// all): SteamVR's own 32-bit runtime is tried instead, once (found as PreferSteamVr finds it: the registry, openvrpaths.vrpath, Steam's folder),
// never back to VDXR. If that one works, the game plays on SteamVR. Nothing of the SteamVR way changes (this is the VDXR start's alone).
bool g_vdxrFellBack = false;
void FallBackFromVdxr(const std::string& why) {
    if (g_vdxrFellBack || g_xrCheck.kind != xrcheck::Runtime::kVdxr || !launchreport::IsVdxr())
        return;
    g_vdxrFellBack = true;
    const std::wstring steamVr = SteamVr32Manifest();
    if (steamVr.empty()) {
        launchreport::Warn("VDXR can't work on this PC (%s), and SteamVR's 32-bit runtime isn't on this PC to try instead. What to do: fix VDXR as "
                           "said above, or install SteamVR from Steam (free), start it once, and start the game with Start BF3 VR.bat",
                           why.c_str());
        return;
    }
    const xrcheck::Finding s = xrcheck::CheckRuntime(steamVr, false);
    if (!s.ok) {
        launchreport::Warn("VDXR can't work on this PC (%s), and SteamVR's runtime can't either: %s. What to do: %s", why.c_str(), s.what.c_str(),
                           s.todo.c_str());
        return;
    }
    if (xrcheck::Elevated()) {
        launchreport::Warn("VDXR can't work on this PC (%s), and SteamVR's runtime can't be put in its place: the game runs as administrator, so "
                           "the OpenXR loader takes the PC's own runtime. What to do: start Steam, the EA app and the game normally, not as "
                           "administrator",
                           why.c_str());
        return;
    }
    SetEnvironmentVariableW(L"XR_RUNTIME_JSON", steamVr.c_str());
    launchreport::Vdxr(false);
    g_xrCheck.manifest = steamVr;
    g_xrCheck.kind = xrcheck::Runtime::kSteamVr;
    g_xrCheck.runtimeTested = false;
    g_xrCheck.problem.clear();
    g_xrCheck.todo.clear();
    launchreport::Warn("VDXR can't work on this PC (%s), so the game tries SteamVR's own OpenXR runtime instead, once (%ls). Virtual Desktop "
                       "plays SteamVR games too: on the headset, connect Virtual Desktop to this PC, and if SteamVR doesn't start by itself, "
                       "start it from Virtual Desktop's menu. To play on VDXR another time, fix it as said above",
                       why.c_str(), steamVr.c_str());
}

// The layer turned off in this game alone (its own disable_environment set for the game: xrcheck::TurnOff), marked so in the list.
bool TurnLayerOff(const xrcheck::Layer& layer) {
    if (!xrcheck::TurnOff(layer))
        return false;
    for (xrcheck::Layer& l : g_xrCheck.layers)
        if (l.manifest == layer.manifest) {
            l.loads = false;
            l.skipped = "turned off in this game by the mod (" + l.m.disableEnv + " set): it can't load into a 32-bit game";
        }
    return true;
}

// An API layer's finding that stops every start (the loader's -32), and the layer turned off in this game alone: the loader passes it over
// then, as it does any layer turned off by its own switch, so the runtime can start. A layer that can't load does nothing in this game but
// stop it: nothing that works is lost.
void TellLayerProblem(const xrcheck::Layer& layer, const xrcheck::Finding& f) {
    const bool off = TurnLayerOff(layer);
    launchreport::Warn("another program's OpenXR add-on (the API layer %s, registered for every 32-bit OpenXR program%s: %ls) can't load into this "
                       "32-bit game: %s. While it's on, no OpenXR runtime can start in this game (the loader's error -32). %s%s",
                       f.name.c_str(), layer.user ? " of this Windows user" : "", layer.manifest.c_str(), f.what.c_str(),
                       off ? "The mod turns it off in this game alone (its own switch, set for the game; nothing on the PC is changed), so the "
                             "runtime can start. To be rid of it for good: "
                           : "What to do: ",
                       f.todo.c_str());
}

// The check before the loader's first start: the manifest it will take for the runtime (its file, its library there and 32-bit; a test
// load of the library for any runtime but SteamVR's: the owner's way through SteamVR stays exactly as it was, its library test-loaded only
// after the loader's own load of it failed), and the implicit API layers it will load into the game.
void CheckBeforeLoader() {
    if (g_xrCheck.done)
        return;
    g_xrCheck.done = true;
    const xrcheck::Target t = xrcheck::LoaderTarget();
    g_xrCheck.manifest = t.manifest;
    g_xrCheck.kind = xrcheck::RuntimeOf(t.manifest);
    if (t.envIgnored)
        launchreport::Warn("the game runs as administrator, so the OpenXR loader ignores the runtime the mod points it at (%ls) and takes this PC's "
                           "own 32-bit one (%ls). What to do: start Steam, the EA app and the game normally, not as administrator (nothing in "
                           "their Properties, Compatibility set to run as administrator)",
                           t.env.c_str(), t.manifest.empty() ? L"none" : t.manifest.c_str());
    const bool test = !t.manifest.empty() && g_xrCheck.kind != xrcheck::Runtime::kSteamVr;
    const xrcheck::Finding f = xrcheck::CheckRuntime(t.manifest, test);
    g_xrCheck.runtimeTested = test;
    if (f.ok) {
        Log("OpenXR check: %s (%ls, %s): %s", xrcheck::RuntimeName(g_xrCheck.kind), t.manifest.c_str(), t.from, f.what.c_str());
    } else {
        TellRuntimeProblem(f);
        FallBackFromVdxr(f.what);
    }
    g_xrCheck.layers = xrcheck::ImplicitLayers();
    if (g_xrCheck.layers.empty())
        Log("OpenXR check: no OpenXR API layer (another program's add-on to every OpenXR program) is registered for 32-bit programs on this PC");
    const std::vector<xrcheck::Layer> layers = g_xrCheck.layers;
    for (const xrcheck::Layer& l : layers) {
        if (!l.loads) {
            Log("OpenXR check: the API layer %s (%ls): %s", l.m.name.empty() ? "?" : l.m.name.c_str(), l.manifest.c_str(), l.skipped.c_str());
            continue;
        }
        const xrcheck::Finding lf = xrcheck::CheckLayer(l, false);
        if (lf.ok)
            Log("OpenXR check: the API layer %s (%ls) loads into every 32-bit OpenXR program, this game too: %s", lf.name.c_str(), l.manifest.c_str(),
                lf.what.c_str());
        else
            TellLayerProblem(l, lf);
    }
}

// After each start the loader made (xrCreateInstance): its own lines about the runtime and the layers into the log (a story told once, again
// only when it changes); after a failure, what it means, and the libraries it couldn't load test-loaded once for Windows' own error.
void AfterLoader(XrResult made) {
    const std::vector<std::string> lines = xrcheck::LoaderLines();
    if (!lines.empty()) {
        std::string all;
        for (const std::string& l : lines)
            all += l + '\n';
        const size_t story = std::hash<std::string>{}(all);
        if (story != g_xrCheck.loaderTold) {
            g_xrCheck.loaderTold = story;
            for (const std::string& l : lines)
                Log("OpenXR loader: %s", l.c_str());
        }
    }
    if (XR_SUCCEEDED(made))
        return;
    const int result = static_cast<int>(made);
    g_xrCheck.notReady = false;
    // (-51: the loader couldn't load the runtime, by its own lines (or there was no runtime to load at all); else the runtime loaded and
    // answered -51 itself: not ready yet (its program not running, the headset not connected). Then nothing is test-loaded and nothing given
    // up on: the same runtime is asked again in 5 s, as before. Without the loader's lines (its words not caught), taken for not ready.)
    const bool loaderFailed = result == XR_ERROR_RUNTIME_UNAVAILABLE && (g_xrCheck.manifest.empty() || xrcheck::LoaderCouldntLoadRuntime(lines));
    if (result == XR_ERROR_RUNTIME_UNAVAILABLE && !loaderFailed) {
        g_xrCheck.notReady = true;
        static bool s_said = false;
        if (!s_said) {
            s_said = true;
            Log("OpenXR check: %s loaded and answered that it isn't available yet (XR_ERROR_RUNTIME_UNAVAILABLE, its own answer: the loader's "
                "lines %s); asked again every 5 s",
                xrcheck::RuntimeName(g_xrCheck.kind), xrcheck::Capturing() ? "say no failure to load it" : "weren't caught, so taken for that");
        }
    }
    std::string unavailable = "the OpenXR loader couldn't load it: its own lines in build\\bf3vr.log say why";
    if (loaderFailed && !g_xrCheck.runtimeTested && !g_xrCheck.manifest.empty()) {
        g_xrCheck.runtimeTested = true;
        const xrcheck::Finding f = xrcheck::CheckRuntime(g_xrCheck.manifest, true);
        if (!f.ok) {
            TellRuntimeProblem(f);
            unavailable = f.what;
        } else {
            Log("OpenXR check: %s's library loads by itself (a test load, freed at once): the loader's own lines above say why it wasn't taken",
                xrcheck::RuntimeName(g_xrCheck.kind));
        }
    }
    // (VDXR the loader couldn't load at all: SteamVR's runtime instead, once. Never on VDXR's own -51, not ready yet: the player asked for VDXR
    // and may connect a moment later. Not for -32, a layer's: turned off below, VDXR tried again.)
    if (loaderFailed)
        FallBackFromVdxr(unavailable);
    if (result == XR_ERROR_FILE_ACCESS_ERROR && !g_xrCheck.layersTested) {
        g_xrCheck.layersTested = true;
        int failing = 0;
        const std::vector<xrcheck::Layer> layers = g_xrCheck.layers;
        for (const xrcheck::Layer& l : layers) {
            if (!l.loads)
                continue;
            const xrcheck::Finding f = xrcheck::CheckLayer(l, true);
            if (f.ok)
                continue;
            ++failing;
            TellLayerProblem(l, f);
        }
        if (!failing)
            launchreport::Warn("the OpenXR loader couldn't load an API layer (another program's add-on to every OpenXR program; its error -32), and the "
                               "mod's own check of the %d registered for 32-bit programs finds none that fails: the loader's own lines in "
                               "build\\bf3vr.log (\"OpenXR loader: ... skipping layer\") name it. What to do: send build\\bf3vr.log",
                               static_cast<int>(g_xrCheck.layers.size()));
    }
}

// The Steam Frame's controllers have a profile of their own (X and Y on the right hand, a D-pad on
// the left); without it SteamVR guesses from the Touch bindings and put crouch on X.
bool RuntimeHasExtension(const char* name) {
    uint32_t count = 0;
    if (XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr, 0, &count, nullptr)) || !count)
        return false;
    std::vector<XrExtensionProperties> props(count, {XR_TYPE_EXTENSION_PROPERTIES});
    if (XR_FAILED(xrEnumerateInstanceExtensionProperties(nullptr, count, &count, props.data())))
        return false;
    for (const XrExtensionProperties& p : props)
        if (std::strcmp(p.extensionName, name) == 0)
            return true;
    return false;
}

bool CreateInstance() {
    std::vector<const char*> extensions = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME};
    bool frame = RuntimeHasExtension(input::kFrameControllerExtension);
    if (frame)
        extensions.push_back(input::kFrameControllerExtension);
    // The other controllers' profiles that need an extension (xrprofiles.h: the HP Reverb G2's, the Vive Cosmos', the Vive Focus 3's, the Pico 4's),
    // each enabled where the runtime offers it; none with [controllers] other_controllers=0 (the instance as before).
    const size_t ownExtensions = extensions.size();
    unsigned profileExtensions = 0;
    std::string offered;
    const bool others = config::Get().otherControllers;
    for (int i = 0; others && i < xrprofiles::kExtensionCount; ++i)
        if (RuntimeHasExtension(xrprofiles::kExtensions[i])) {
            extensions.push_back(xrprofiles::kExtensions[i]);
            profileExtensions |= 1u << i;
            offered += offered.empty() ? "" : ", ";
            offered += xrprofiles::kExtensions[i];
        }
    if (const char* joints = fingerfollow::JointsExtension(&RuntimeHasExtension))
        extensions.push_back(joints);  // (only when asked for: [controllers] finger_joints; dropped below with the others if the instance is refused)
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
    strcpy_s(ci.applicationInfo.applicationName, "BF3 VR");
    ci.applicationInfo.applicationVersion = 2;
    strcpy_s(ci.applicationInfo.engineName, "bf3vr");
    ci.applicationInfo.apiVersion = XR_API_VERSION_1_0;
    ci.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    ci.enabledExtensionNames = extensions.data();
    Log("Controllers: Steam Frame controller profile %s", frame ? "available" : "not offered by this runtime");
    if (profileExtensions)
        Log("Controllers: other controllers' extensions offered by this runtime, enabled: %s", offered.c_str());
    XrResult made = xrCreateInstance(&ci, &g_instance);
    if (XR_FAILED(made) && extensions.size() > ownExtensions) {
        // (A runtime offering one and then refusing the instance with it: never VR lost for another controller's profile. Again without them.)
        Check(made, "xrCreateInstance with the other controllers' extensions");
        extensions.resize(ownExtensions);
        fingerfollow::JointsRefused();
        profileExtensions = 0;
        ci.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        g_instance = XR_NULL_HANDLE;
        made = xrCreateInstance(&ci, &g_instance);
        Log("Controllers: the instance made again without the other controllers' extensions: %s", XR_SUCCEEDED(made) ? "made" : "refused too");
    }
    input::SetProfileExtensions(profileExtensions);
    const bool madeIt = Check(made, "xrCreateInstance");
    AfterLoader(made);
    if (!madeIt) {
        // (Step 3's reason: what the check found, else what the loader's result means.)
        const char* named = xrcheck::ResultName(static_cast<int>(made));
        g_noVrCause = g_xrCheck.problem.empty() && g_xrCheck.notReady ? novr::Cause::kNotReady : novr::Cause::kRuntime;
        if (!g_xrCheck.problem.empty())
            launchreport::Note(launchreport::kRuntime, "%s (xrCreateInstance: %s)", g_xrCheck.problem.c_str(), named ? named : "?");
        else if (g_xrCheck.notReady)
            launchreport::Note(launchreport::kRuntime, launchreport::IsVdxr()
                                   ? "Virtual Desktop's OpenXR runtime (VDXR) is there and loads, but says it isn't ready yet (xrCreateInstance: %s): start "
                                     "the Virtual Desktop Streamer on this PC and connect Virtual Desktop on the headset to it; the game asks again every 5 s"
                                   : "the OpenXR runtime is there and loads, but says it isn't ready yet (xrCreateInstance: %s): start SteamVR and make "
                                     "sure the headset shows in it; the game asks again every 5 s",
                               named ? named : "?");
        else if (made == XR_ERROR_FILE_ACCESS_ERROR)
            launchreport::Note(launchreport::kRuntime, "%s (xrCreateInstance: %s; the LAUNCH PROBLEM lines above name it)",
                               xrcheck::CreateInstanceWords(static_cast<int>(made)), named);
        else
            launchreport::Note(launchreport::kRuntime, launchreport::IsVdxr()
                                   ? "Virtual Desktop's OpenXR runtime (VDXR) wouldn't start: %s (xrCreateInstance: %s; is the Virtual Desktop Streamer running?)"
                                   : "the OpenXR runtime wouldn't start: %s (xrCreateInstance: %s; is SteamVR installed and running?)",
                               xrcheck::CreateInstanceWords(static_cast<int>(made)), named ? named : "?");
        return false;
    }

    XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};
    const bool named = XR_SUCCEEDED(xrGetInstanceProperties(g_instance, &props));
    buzzrun::SetRuntime(named ? props.runtimeName : "");
    if (named)
        Log("OpenXR runtime: %s %u.%u.%u", props.runtimeName, XR_VERSION_MAJOR(props.runtimeVersion),
            XR_VERSION_MINOR(props.runtimeVersion), XR_VERSION_PATCH(props.runtimeVersion));

    XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};
    si.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    if (!Check(xrGetSystem(g_instance, &si, &g_system), "xrGetSystem (is the headset connected?)")) {
        g_noVrCause = novr::Cause::kNoHeadset;
        launchreport::Note(launchreport::kRuntime, launchreport::IsVdxr()
                               ? "the OpenXR runtime %s started but sees no headset (xrGetSystem failed: is Virtual Desktop on the headset connected to this PC?)"
                               : "the OpenXR runtime %s started but sees no headset (xrGetSystem failed: is the headset connected and shown in SteamVR?)",
                           named ? props.runtimeName : "(unnamed)");
        return false;
    }

    XrSystemProperties sys{XR_TYPE_SYSTEM_PROPERTIES};
    const bool described = XR_SUCCEEDED(xrGetSystemProperties(g_instance, g_system, &sys));
    if (described)
        Log("Headset: %s", sys.systemName);
    lensfitrun::SetHeadset(described ? sys.systemName : "", described ? sys.graphicsProperties.maxSwapchainImageWidth : 0, described ? sys.graphicsProperties.maxSwapchainImageHeight : 0);
    // A headset whose own field each eye's picture must be drawn off-centre for (views.h OffCentreFrom::kDefault): a Pimax, by its SteamVR driver's name (aapvr) or its own.
    // Its compositor showed a centred picture's two eyes' worlds apart (the player's double image, 2026-12-17, on a Dream Air SE), which "offcentre 0.105 0" took away: the
    // very move its field gives (offcentre.h FromField).
    g_needsOffCentre = described && (offcentre::NameHas(sys.systemName, "aapvr") || offcentre::NameHas(sys.systemName, "pimax"));
    if (g_needsOffCentre)
        Log("Headset: a Pimax: each eye's picture drawn off-centre by the headset's own field (weapon.txt \"offcentre 0 0\" draws them centred)");
    launchreport::Ok(launchreport::kRuntime, "the VR runtime %s found the headset %s", named ? props.runtimeName : "(unnamed)",
                     described ? sys.systemName : "(unnamed)");
    return true;
}

// The runtime must composite on the same GPU the game renders on.
bool CheckGraphicsRequirements(ID3D11Device* device) {
    PFN_xrGetD3D11GraphicsRequirementsKHR getRequirements = nullptr;
    if (!Check(xrGetInstanceProcAddr(g_instance, "xrGetD3D11GraphicsRequirementsKHR",
                                     reinterpret_cast<PFN_xrVoidFunction*>(&getRequirements)),
               "xrGetInstanceProcAddr"))
        return false;
    XrGraphicsRequirementsD3D11KHR reqs{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
    if (!Check(getRequirements(g_instance, g_system, &reqs), "xrGetD3D11GraphicsRequirementsKHR"))
        return false;

    IDXGIDevice* dxgiDevice = nullptr;
    IDXGIAdapter* adapter = nullptr;
    DXGI_ADAPTER_DESC desc{};
    if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&dxgiDevice)))) {
        if (SUCCEEDED(dxgiDevice->GetAdapter(&adapter))) {
            adapter->GetDesc(&desc);
            adapter->Release();
        }
        dxgiDevice->Release();
    }
    Log("Game GPU: %ls", desc.Description);
    // Retrying can't fix either of these.
    if (std::memcmp(&desc.AdapterLuid, &reqs.adapterLuid, sizeof(LUID)) != 0) {
        Log("Game is rendering on a different GPU than the headset runtime wants; VR inactive");
        g_failed = true;
        g_noVrCause = novr::Cause::kWrongCard;
        return false;
    }
    if (device->GetFeatureLevel() < reqs.minFeatureLevel) {
        Log("Game D3D feature level is below the runtime minimum; VR inactive");
        g_failed = true;
        g_noVrCause = novr::Cause::kOldLevel;
        return false;
    }
    return true;
}

bool CreateReferenceSpace(XrReferenceSpaceType type, const XrPosef& pose, XrSpace& out) {
    XrReferenceSpaceCreateInfo rs{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rs.referenceSpaceType = type;
    rs.poseInReferenceSpace = pose;
    return Check(xrCreateReferenceSpace(g_session, &rs, &out), "xrCreateReferenceSpace");
}

bool CreateSession(ID3D11Device* device) {
    XrGraphicsBindingD3D11KHR binding{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
    binding.device = device;
    XrSessionCreateInfo ci{XR_TYPE_SESSION_CREATE_INFO};
    ci.next = &binding;
    ci.systemId = g_system;
    if (!Check(xrCreateSession(g_instance, &ci, &g_session), "xrCreateSession"))
        return false;
    // What the headset asks for per eye (SteamVR's resolution setting), against [window] size.
    uint32_t viewCount = 0;
    XrViewConfigurationView configViews[2] = {{XR_TYPE_VIEW_CONFIGURATION_VIEW}, {XR_TYPE_VIEW_CONFIGURATION_VIEW}};
    if (XR_SUCCEEDED(xrEnumerateViewConfigurationViews(g_instance, g_system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                                                       2, &viewCount, configViews)) &&
        viewCount > 0)
        Log("Headset: %ux%u per eye recommended (at most %ux%u); the game draws %d per eye ([window] size)",
            configViews[0].recommendedImageRectWidth, configViews[0].recommendedImageRectHeight,
            configViews[0].maxImageRectWidth, configViews[0].maxImageRectHeight, lensfitrun::Size());

    const XrPosef identity{{0, 0, 0, 1}, {0, 0, 0}};
    return CreateReferenceSpace(XR_REFERENCE_SPACE_TYPE_LOCAL, identity, g_localSpace) &&
           CreateReferenceSpace(XR_REFERENCE_SPACE_TYPE_LOCAL, identity, g_space) &&
           CreateReferenceSpace(XR_REFERENCE_SPACE_TYPE_VIEW, identity, g_viewSpace);
}

bool Init(ID3D11Device* device) {
    if (!g_device) {
        g_device = device;
        g_device->AddRef();
    }
    return CreateInstance() && CheckGraphicsRequirements(device) && CreateSession(device);
}

// The OpenXR loader explains which runtime and API layers it found and loaded, and why one failed: its errors on stderr, and with
// XR_LOADER_DEBUG=all everything (its warnings too: a layer it skipped) on stdout, which only stderr was sent on from (to bf3vr_xr.log):
// a game has no standard output, so the rest was lost. Both now go to bf3vr_xr.log (xrcheck::CaptureLoader), and the lines about the runtime
// and the layers into bf3vr.log after each start (AfterLoader). And any OpenXR/VR settings the game inherited from its launcher are noted.
void EnableLoaderDiagnostics() {
    wchar_t path[MAX_PATH];
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&EnableLoaderDiagnostics), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    if (wchar_t* slash = wcsrchr(path, L'\\'))
        wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"bf3vr_xr.log");
    if (xrcheck::CaptureLoader(path))
        SetEnvironmentVariableA("XR_LOADER_DEBUG", "all");
    else
        Log("OpenXR loader: its own lines can't be kept (build\\bf3vr_xr.log can't be made: error %lu)", GetLastError());

    if (wchar_t* env = GetEnvironmentStringsW()) {
        for (const wchar_t* var = env; *var; var += wcslen(var) + 1) {
            if (_wcsnicmp(var, L"XR_", 3) == 0 || _wcsnicmp(var, L"VR_", 3) == 0 || wcsstr(var, L"OPENXR") ||
                wcsstr(var, L"OpenXR") || _wcsnicmp(var, L"STEAMVR", 7) == 0)
                Log("Inherited env: %ls", var);
        }
        FreeEnvironmentStringsW(env);
    }
}

// Steam hands games it launches while SteamVR is running an XR_RUNTIME_JSON that names the
// 64-bit runtime (steamxr_win64.json). A 32-bit game like BF3 can't load it, and the loader
// gives up with "runtime unavailable". Point it at the 32-bit runtime instead.
void FixRuntimeOverride() {
    if (sizeof(void*) != 4)
        return;
    wchar_t value[MAX_PATH] = {};
    if (!GetEnvironmentVariableW(L"XR_RUNTIME_JSON", value, MAX_PATH))
        return;
    std::wstring path(value);
    size_t pos = path.rfind(L"win64");
    if (pos == std::wstring::npos)
        return;
    path.replace(pos, 5, L"win32");
    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        SetEnvironmentVariableW(L"XR_RUNTIME_JSON", path.c_str());
        Log("XR_RUNTIME_JSON pointed at a 64-bit runtime; using %ls", path.c_str());
    } else {
        // No 32-bit file next to it: fall back to the registered 32-bit runtime.
        SetEnvironmentVariableW(L"XR_RUNTIME_JSON", nullptr);
        Log("XR_RUNTIME_JSON pointed at a 64-bit runtime; cleared it to use the registered 32-bit one");
    }
}

// A registry string under HKLM in the 32-bit view (the one a 32-bit OpenXR loader reads), or empty.
std::wstring Registry32(const wchar_t* key, const wchar_t* name) {
    HKEY k = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, key, 0, KEY_READ | KEY_WOW64_32KEY, &k) != ERROR_SUCCESS)
        return {};
    wchar_t value[MAX_PATH * 2] = {};
    DWORD size = sizeof(value) - sizeof(wchar_t), type = 0;
    const bool ok = RegQueryValueExW(k, name, nullptr, &type, reinterpret_cast<BYTE*>(value), &size) == ERROR_SUCCESS &&
                    (type == REG_SZ || type == REG_EXPAND_SZ);
    RegCloseKey(k);
    return ok ? value : std::wstring();
}

bool FileThere(const std::wstring& path) {
    const DWORD a = path.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// SteamVR's 32-bit OpenXR runtime (steamxr_win32.json) where this PC has one: among the 32-bit runtimes registered as
// available, else in SteamVR's own folder as SteamVR last wrote it (%LOCALAPPDATA%\openvr\openvrpaths.vrpath), else in
// Steam's folder. Empty: none found.
std::wstring SteamVr32Manifest() {
    HKEY k = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1\\AvailableRuntimes", 0, KEY_READ | KEY_WOW64_32KEY, &k) ==
        ERROR_SUCCESS) {
        std::wstring found;
        for (DWORD i = 0; found.empty(); ++i) {
            wchar_t name[MAX_PATH * 2];
            DWORD length = static_cast<DWORD>(std::size(name));
            if (RegEnumValueW(k, i, name, &length, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
                break;
            if (xrpick::IsSteamVr32(name) && FileThere(name))
                found = name;
        }
        RegCloseKey(k);
        if (!found.empty())
            return found;
    }
    wchar_t local[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH)) {
        // {"runtime": ["C:\\Program Files (x86)\\Steam\\steamapps\\common\\SteamVR"], ...}: its folders, JSON escapes undone.
        FILE* f = nullptr;
        if (_wfopen_s(&f, (std::wstring(local) + L"\\openvr\\openvrpaths.vrpath").c_str(), L"rb") == 0 && f) {
            std::string text(64 * 1024, '\0');
            text.resize(fread(text.data(), 1, text.size(), f));
            fclose(f);
            const size_t runtime = text.find("\"runtime\"");
            const size_t open = runtime == std::string::npos ? std::string::npos : text.find('[', runtime);
            const size_t close = open == std::string::npos ? std::string::npos : text.find(']', open);
            for (size_t q = open; close != std::string::npos && (q = text.find('"', q + 1)) < close;) {
                std::wstring folder;
                size_t e = q + 1;
                for (; e < close && text[e] != '"'; ++e) {
                    if (text[e] == '\\' && e + 1 < close)
                        ++e;
                    folder += static_cast<unsigned char>(text[e]);  // (a folder's name outside ASCII isn't found this way)
                }
                q = e;
                if (FileThere(folder + L"\\steamxr_win32.json"))
                    return folder + L"\\steamxr_win32.json";
            }
        }
    }
    HKEY steam = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &steam) == ERROR_SUCCESS) {
        wchar_t path[MAX_PATH] = {};
        DWORD size = sizeof(path) - sizeof(wchar_t), type = 0;
        const bool ok = RegQueryValueExW(steam, L"SteamPath", nullptr, &type, reinterpret_cast<BYTE*>(path), &size) == ERROR_SUCCESS && type == REG_SZ;
        RegCloseKey(steam);
        const std::wstring manifest = std::wstring(path) + L"\\steamapps\\common\\SteamVR\\steamxr_win32.json";
        if (ok && FileThere(manifest))
            return manifest;
    }
    return {};
}

// Virtual Desktop's own 32-bit OpenXR runtime (VDXR: virtualdesktop-openxr-32.json, part of the Virtual Desktop Streamer) where
// this PC has one: among the 32-bit runtimes registered as available, else the 32-bit active one, else beside the 64-bit one
// registered as available, else in the Streamer's usual folder. Empty: none found.
std::wstring Vdxr32Manifest() {
    auto search = [](REGSAM view, bool beside) {
        std::wstring found;
        HKEY k = nullptr;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\OpenXR\\1\\AvailableRuntimes", 0, KEY_READ | view, &k) != ERROR_SUCCESS)
            return found;
        for (DWORD i = 0; found.empty(); ++i) {
            wchar_t name[MAX_PATH * 2];
            DWORD length = static_cast<DWORD>(std::size(name));
            if (RegEnumValueW(k, i, name, &length, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
                break;
            std::wstring path = name;
            if (beside && xrpick::FileName(path) == L"virtualdesktop-openxr.json")
                path = path.substr(0, path.find_last_of(L"\\/") + 1) + L"virtualdesktop-openxr-32.json";
            if (xrpick::IsVdxr32(path) && FileThere(path))
                found = path;
        }
        RegCloseKey(k);
        return found;
    };
    std::wstring found = search(KEY_WOW64_32KEY, false);
    if (found.empty()) {
        const std::wstring active = Registry32(L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime");
        if (xrpick::IsVdxr32(active) && FileThere(active))
            found = active;
    }
    if (found.empty())
        found = search(KEY_WOW64_64KEY, true);
    wchar_t programs[MAX_PATH] = {};
    if (found.empty() && GetEnvironmentVariableW(L"ProgramW6432", programs, MAX_PATH)) {
        const std::wstring path = std::wstring(programs) + L"\\Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr-32.json";
        if (FileThere(path))
            found = path;
    }
    return found;
}

// The runtime the launcher asked for: build\runtime.txt, written at each start ("vdxr" by Start BF3 VR (VDXR).bat, "steamvr" by
// Start BF3 VR.bat): its first word that isn't a comment, lowered. Empty: no file, or one from another start (the game started
// some other way since: a "vdxr" left over mustn't send a later start to VDXR; review of 2026-11-18).
std::string RuntimeAsked() {
    wchar_t path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&RuntimeAsked), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring file = path;
    file.resize(file.find_last_of(L'\\') + 1);
    file += L"runtime.txt";
    // This start's only: written before the game started, within 20 minutes (the launcher waits up to 4 for SteamVR, then up to
    // 10 for the game).
    WIN32_FILE_ATTRIBUTE_DATA info;
    if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &info))
        return {};
    FILETIME created, exited, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        const auto ticks = [](const FILETIME& t) {
            return static_cast<long long>((static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime);
        };
        constexpr long long kMinute = 600000000LL;  // in FILETIME's 100 ns
        const long long age = ticks(created) - ticks(info.ftLastWriteTime);
        if (age > 20 * kMinute || age < -kMinute) {
            Log("build\\runtime.txt is from another start (written %.1f minutes before the game started): not used",
                static_cast<double>(age) / kMinute);
            return {};
        }
    }
    FILE* f = nullptr;
    if (_wfopen_s(&f, file.c_str(), L"rb") || !f)
        return {};
    std::string text(4096, '\0');
    text.resize(fread(text.data(), 1, text.size(), f));
    fclose(f);
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF)
        text.erase(0, 3);
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        size_t i = at;
        while (i < end && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r'))
            ++i;
        if (i < end && text[i] != '#') {
            std::string word;
            for (; i < end && std::isalnum(static_cast<unsigned char>(text[i])); ++i)
                word += static_cast<char>(std::tolower(static_cast<unsigned char>(text[i])));
            if (!word.empty())
                return word;
        }
        at = end + 1;
    }
    return {};
}

// SteamVR's 32-bit runtime preferred over another (xrpick.h), in the game's own environment, before the loader starts; VDXR
// when the launcher asked for it.
void PreferSteamVr() {
    if (sizeof(void*) != 4)
        return;
    wchar_t value[MAX_PATH * 2] = {};
    const std::wstring override = GetEnvironmentVariableW(L"XR_RUNTIME_JSON", value, MAX_PATH * 2) ? value : L"";
    const std::wstring active = Registry32(L"SOFTWARE\\Khronos\\OpenXR\\1", L"ActiveRuntime");
    const std::wstring steamVr = SteamVr32Manifest();
    const std::string asked = RuntimeAsked();
    // A test's pretend headset (tools/pretendxr.cpp: the real one asleep or away): only with its manifest beside the mod, which no release has.
    if (asked == "pretend") {
        wchar_t own[MAX_PATH] = {};
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&RuntimeAsked), &self);
        GetModuleFileNameW(self, own, MAX_PATH);
        std::wstring manifest = own;
        manifest.resize(manifest.find_last_of(L'\\') + 1);
        manifest += L"pretendxr.json";
        if (FileThere(manifest)) {
            SetEnvironmentVariableW(L"XR_RUNTIME_JSON", manifest.c_str());
            Log("OpenXR runtime choice: a test's pretend headset (%ls; build\\runtime.txt \"pretend\"): nothing of SteamVR's, and nobody can wear it",
                manifest.c_str());
            return;
        }
        Log("OpenXR runtime: a pretend headset asked for (build\\runtime.txt), but pretendxr.json isn't beside the mod: the runtime as without it");
    }
    const bool vdxr = asked == "vdxr";
    const std::wstring vd = vdxr ? Vdxr32Manifest() : std::wstring();
    if (!asked.empty())
        Log("OpenXR runtime asked for by the launcher: %s (build\\runtime.txt)%s%ls", asked.c_str(), vdxr ? "; VDXR's 32-bit manifest: " : "",
            vdxr ? (vd.empty() ? L"not found" : vd.c_str()) : L"");
    const xrpick::Choice choice = xrpick::Pick(override, active, steamVr, config::Get().preferSteamVr, vdxr, vd);
    if (choice.vdxrMissing)
        launchreport::Warn("VDXR was asked for (Start BF3 VR (VDXR).bat), but Virtual Desktop's 32-bit OpenXR runtime "
                           "(virtualdesktop-openxr-32.json, part of the Virtual Desktop Streamer) isn't on this PC: update the Virtual "
                           "Desktop Streamer, or start with Start BF3 VR.bat to play through SteamVR. %s",
                           choice.set || xrpick::IsSteamVr32(override.empty() ? active : override) ? "SteamVR's runtime is used now"
                                                                                                    : "The PC's own OpenXR runtime is used now");
    if (choice.vdxr) {
        launchreport::Vdxr();
        launchreport::Line("VDXR: the game runs on Virtual Desktop's own OpenXR runtime, not SteamVR (keep SteamVR closed)");
    }
    if (choice.set) {
        SetEnvironmentVariableW(L"XR_RUNTIME_JSON", choice.manifest.c_str());
        Log("OpenXR runtime choice: %s (%ls) for this game: %s (was %ls)", choice.vdxr ? "Virtual Desktop's VDXR" : "SteamVR's 32-bit one",
            choice.manifest.c_str(), choice.why, override.empty() ? (active.empty() ? L"none" : active.c_str()) : override.c_str());
    } else {
        Log("OpenXR runtime choice: %s (XR_RUNTIME_JSON %ls; the 32-bit active runtime %ls)", choice.why, override.empty() ? L"not set" : override.c_str(),
            active.empty() ? L"none" : active.c_str());
    }
}

// Each grip's turn against the right controller's aim while the gun is held in two hands the usual way (right on the pistol grip, left on
// its front), averaged and logged every 10 s: the numbers the others' view of the wrists will be built from (the hands' rotation for the
// others: what each grip's turn is when the hands are where the game's animation has them; nothing guessed). Log only.
void RecordGripTurns(const XrPosef& aim, const XrPosef& left, const XrPosef& right) {
    struct Q {
        double x, y, z, w;
    };
    auto conjMul = [](const XrQuaternionf& a, const XrQuaternionf& b) {  // conj(a) * b
        const double ax = -a.x, ay = -a.y, az = -a.z, aw = a.w;
        return Q{aw * b.x + ax * b.w + ay * b.z - az * b.y, aw * b.y - ax * b.z + ay * b.w + az * b.x, aw * b.z + ax * b.y - ay * b.x + az * b.w,
                 aw * b.w - ax * b.x - ay * b.y - az * b.z};
    };
    static Q s_sum[2] = {};
    static unsigned s_n = 0;
    static ULONGLONG s_said = GetTickCount64();
    const Q rel[2] = {conjMul(aim.orientation, left.orientation), conjMul(aim.orientation, right.orientation)};
    for (int i = 0; i < 2; ++i) {
        const Q& r = rel[i];
        const double sign = s_n && s_sum[i].x * r.x + s_sum[i].y * r.y + s_sum[i].z * r.z + s_sum[i].w * r.w < 0 ? -1.0 : 1.0;  // one hemisphere
        s_sum[i] = {s_sum[i].x + sign * r.x, s_sum[i].y + sign * r.y, s_sum[i].z + sign * r.z, s_sum[i].w + sign * r.w};
    }
    ++s_n;
    if (GetTickCount64() - s_said < 10000)
        return;
    s_said = GetTickCount64();
    char words[2][96];
    for (int i = 0; i < 2; ++i) {
        const Q& s = s_sum[i];
        const double n = std::sqrt(s.x * s.x + s.y * s.y + s.z * s.z + s.w * s.w);
        const double angle = n > 0 ? 2.0 * std::acos(std::min(1.0, std::fabs(s.w) / n)) * 57.29578 : 0.0;
        std::snprintf(words[i], sizeof(words[i]), "(%.4f %.4f %.4f %.4f), %.1f degrees", n > 0 ? s.x / n : 0.0, n > 0 ? s.y / n : 0.0,
                      n > 0 ? s.z / n : 0.0, n > 0 ? s.w / n : 1.0, angle);
    }
    Log("Grip turns: against the right aim, the gun in two hands (%u frames): left grip %s; right grip %s (x y z w, OpenXR)", s_n, words[0], words[1]);
    s_sum[0] = s_sum[1] = {};
    s_n = 0;
}

// Together mode: this player's head and hands for the others (posewire.h, posebridge.h), from the room-space poses of this frame.
void PublishPose(const XrPosef& head) {
    static unsigned seq = 0;
    char line[256];
    auto of = [](const XrPosef& p) {
        posewire::Pose out;
        out.q = {p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w};
        out.p = {p.position.x, p.position.y, p.position.z};
        return out;
    };
    if (posebridge::Seated()) {
        posewire::Wire seat;
        float cameraYaw = 0.0f, taken = 0.0f;
        const bool shown = camera::ShownTurn(cameraYaw, taken);
        const float ahead = cameraYaw + taken;
        if (posewire::MakeSeated(of(head), shown ? &ahead : nullptr, seat))
            if (const int n = posewire::Format(line, sizeof(line), ++seq, GetTickCount64(), seat))
                posebridge::Publish(line, n);
        return;
    }
    XrPosef aimPose, hand[2];
    const bool aim = input::AimPose(aimPose);
    const bool tracked[2] = {input::HandPose(0, hand[0]), input::HandPose(1, hand[1])};
    const bool usualHold = aim && tracked[0] && tracked[1] && hands::TwoHands() && hands::GripHand() == 1;
    if (usualHold)
        RecordGripTurns(aimPose, hand[0], hand[1]);
    const posewire::Pose h = of(head), a = of(aimPose), l = of(hand[0]), r = of(hand[1]);
    float room[3] = {};
    const bool leaning = headmove::RoomMove(room);
    const posewire::V lean{room[0], room[1], room[2]};
    posewire::Wire wire;
    if (!posewire::Make(h, aim ? &a : nullptr, tracked[0] ? &l : nullptr, tracked[1] ? &r : nullptr, wire, leaning ? &lean : nullptr))
        return;
    // The wrists' turns (issue #18): the left grip against its usual seat on the gun, learned while the gun is held the usual way (none
    // until then, and none for a hand not tracked: the animation's hand); the gun's cant from the right controller's aim.
    static posewire::GripNormal s_leftSeat;
    if (aim) {
        const posewire::Qn leftRel = posewire::Normal(posewire::Mul(posewire::Conj(a.q), l.q));
        if (usualHold)
            s_leftSeat.Add(leftRel);
        wire.hasTurns = true;
        wire.leftTurn = tracked[0] ? s_leftSeat.Turn(leftRel) : posewire::Qn{};
        wire.rightTurn = posewire::Cant(a.q);
        static bool s_said = false;
        if (s_leftSeat.Ready() && !std::exchange(s_said, true))
            Log("Pose: the left grip's usual seat on the gun learned (%u frames held the usual way): its turn away from it goes to the others", s_leftSeat.frames);
    }
    // The fingers (issue #21): each hand's grip and trigger as the controllers read them; none while neither grip is read (no session focus).
    if (input::SqueezeRead(0) || input::SqueezeRead(1)) {
        wire.hasFingers = true;
        for (int i = 0; i < 2; ++i)
            wire.grip[i] = input::Squeeze(i), wire.trigger[i] = input::Trigger(i);
    }
    wire.leftOnGun = hands::TwoHands();
    // (on the sling, lying, flying into a hand: the others hang it on the sling; dormant hands hold it. Not while the knife or M67 is drawn in a VR
    // hand: the rifle hangs then, but the game's weapon is that item, and the others hung it on the chest, bench 2026-12-16)
    const int itemHand = hands::ItemHand();
    wire.gunAway = !hands::HoldsGun() && itemHand < 0;
    wire.itemLeft = itemHand == 0;
    const int itemWhat = hands::ItemWhat();
    wire.itemKnife = itemWhat == 1;
    wire.itemGrenade = itemWhat == 2;
    // (a reload by hand, #21: the magazine in a hand, the gun's own out of it)
    wire.magIn[0] = hands::MagazineIn(0), wire.magIn[1] = hands::MagazineIn(1);
    wire.magOut = !wire.gunAway && itemHand < 0 && (skin::MagazineOut() || hands::PistolMagazineAway());
    // (The item in the left: its turn is the left controller's aim in the right one's frame, as hands.cpp draws it at the left's aim (AimFromGrip, the
    // grip itself when that isn't learned yet), not the grip's turn from its seat on a gun it isn't holding.)
    if (wire.itemLeft && itemWhat && aim && tracked[0]) {
        XrPosef leftAim;
        const posewire::Qn lq = input::AimFromGrip(0, hand[0], leftAim) ? posewire::Qn{leftAim.orientation.x, leftAim.orientation.y, leftAim.orientation.z, leftAim.orientation.w} : l.q;
        wire.leftTurn = posewire::Normal(posewire::Mul(posewire::Conj(a.q), lq));
    }
    if (const int n = posewire::Format(line, sizeof(line), ++seq, GetTickCount64(), wire))
        posebridge::Publish(line, n);
}

// Together mode: whether a headset is there, asked on a thread of its own. An instance the runtime can't make takes about 6 s
// to fail (SteamVR without a headset, 2026-12-01, twice per try), and TryInit runs on the game's render thread: in the campaign
// the game waits, on a server the client froze for 12 s every 5 s. The render thread makes its instance only once this has made
// one and found a head-mounted system.
enum ProbeState { kProbeIdle, kProbeRunning, kProbeReady };
std::atomic<int> g_probe{kProbeIdle};

void ProbeHeadset() {
    XrInstance instance = XR_NULL_HANDLE;
    XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO};
    strcpy_s(ci.applicationInfo.applicationName, "bf3vr probe");
    ci.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
    const char* extensions[] = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME};
    ci.enabledExtensionCount = 1;
    ci.enabledExtensionNames = extensions;
    bool ready = false;
    if (XR_SUCCEEDED(xrCreateInstance(&ci, &instance))) {
        XrSystemGetInfo si{XR_TYPE_SYSTEM_GET_INFO};
        si.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        XrSystemId system = XR_NULL_SYSTEM_ID;
        ready = XR_SUCCEEDED(xrGetSystem(instance, &si, &system));
        xrDestroyInstance(instance);
    }
    g_probe.store(ready ? kProbeReady : kProbeIdle, std::memory_order_release);
}

// Brings up OpenXR on the game's device. If SteamVR isn't running yet, tries again every
// few seconds, so it can be started after the game.
bool TryInit(IDXGISwapChain* swap) {
    if (g_session)
        return true;
    static bool diagnosticsOn = false;
    if (!diagnosticsOn) {
        EnableLoaderDiagnostics();
        FixRuntimeOverride();
        PreferSteamVr();
        CheckBeforeLoader();  // (the runtime and the API layers the loader will take, checked: xrcheck.h)
        diagnosticsOn = true;
    }
    static ULONGLONG nextAttempt = 0;
    ULONGLONG now = GetTickCount64();
    if (now < nextAttempt)
        return false;
    nextAttempt = now + 5000;

    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether && g_probe.load(std::memory_order_acquire) != kProbeReady) {
        int idle = kProbeIdle;
        if (g_probe.compare_exchange_strong(idle, kProbeRunning)) {
            static bool said = false;
            if (!said) {
                said = true;
                Log("OpenXR: together mode asks for the headset off the game's render thread (the game plays on meanwhile)");
            }
            std::thread(ProbeHeadset).detach();
        }
        return false;
    }

    ID3D11Device* device = nullptr;
    if (FAILED(swap->GetDevice(IID_PPV_ARGS(&device)))) {
        Log("Swap chain is not D3D11; VR inactive");
        g_failed = true;
        g_noVrCause = novr::Cause::kNotD3d11;
        launchreport::Problem(launchreport::kSession, "the game's picture isn't Direct3D 11, so VR can't start");
        return false;
    }
    g_noVrCause = novr::Cause::kNone;  // (this try's own, never an older one's)
    bool ok = Init(device);
    device->Release();
    if (!ok && g_noVrCause == novr::Cause::kNone)
        g_noVrCause = novr::Cause::kSession;  // (the runtime and the headset there: the session itself refused, or a call before it)
    if (ok) {
        Log("OpenXR session created");
        launchreport::Ok(launchreport::kSession, "the VR session is made");
        input::Init(g_instance, g_session);  // the mod still works without controllers
        return true;
    }
    if (g_failed)
        launchreport::Problem(launchreport::kSession, "VR can't start in this game (the lines above say why)");
    else
        launchreport::Note(launchreport::kSession, "the VR session couldn't be made yet (the OpenXR lines above say why)");

    // Destroying the instance destroys everything created from it.
    if (g_instance)
        xrDestroyInstance(g_instance);
    g_instance = XR_NULL_HANDLE;
    g_system = XR_NULL_SYSTEM_ID;
    g_session = XR_NULL_HANDLE;
    g_localSpace = g_space = g_viewSpace = XR_NULL_HANDLE;
    g_probe.store(kProbeIdle, std::memory_order_release);  // (together mode: asked off the render thread again first)
    if (!g_failed)
        Log("OpenXR not available yet (is SteamVR running and the headset on?); retrying in 5 s");
    return false;
}

// Pick a runtime swapchain format that CopyResource accepts from the game's back buffer.
// The sRGB variant is preferred: the game writes gamma-encoded values, so the
// compositor should read them as sRGB.
DXGI_FORMAT PickSwapchainFormat(DXGI_FORMAT source) {
    DXGI_FORMAT wanted[2] = {};
    switch (source) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS:
    case DXGI_FORMAT_R8G8B8A8_UNORM:
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
        wanted[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        wanted[1] = DXGI_FORMAT_R8G8B8A8_UNORM;
        break;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS:
    case DXGI_FORMAT_B8G8R8A8_UNORM:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
        wanted[0] = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        wanted[1] = DXGI_FORMAT_B8G8R8A8_UNORM;
        break;
    default:
        return DXGI_FORMAT_UNKNOWN;
    }

    uint32_t count = 0;
    xrEnumerateSwapchainFormats(g_session, 0, &count, nullptr);
    std::vector<int64_t> formats(count);
    xrEnumerateSwapchainFormats(g_session, count, &count, formats.data());
    for (DXGI_FORMAT f : wanted)
        if (std::find(formats.begin(), formats.end(), static_cast<int64_t>(f)) != formats.end())
            return f;
    return DXGI_FORMAT_UNKNOWN;
}

void WaitHandover();

void DestroySwapchains() {
    WaitHandover();  // a frame still being handed over uses them
    for (Swapchain& sc : g_swapchains) {
        if (sc.handle)
            xrDestroySwapchain(sc.handle);
        sc = {};
    }
    if (g_fillChain.handle)
        xrDestroySwapchain(g_fillChain.handle);
    g_fillChain = {};
    if (g_hintChain.handle)
        xrDestroySwapchain(g_hintChain.handle);
    g_hintChain = {};
    g_fillActive = false;
    edgefill::Reset();
    g_scWidth = g_scHeight = 0;
    g_scSourceFormat = DXGI_FORMAT_UNKNOWN;
    depth3d::Reset();
    ResetEyes();
    if (g_mirror)
        g_mirror->Release();
    g_mirror = nullptr;
    g_mirrorValid = false;
    for (ID3D11Texture2D*& eye : g_previewEyes) {
        if (eye)
            eye->Release();
        eye = nullptr;
    }
}

void UpdateMirror(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, int eye) {
    if (!config::Get().mirrorOneEye)
        return;
    if (!g_mirror) {
        D3D11_TEXTURE2D_DESC copy = desc;
        copy.Usage = D3D11_USAGE_DEFAULT;
        copy.BindFlags = 0;
        copy.CPUAccessFlags = 0;
        copy.MiscFlags = 0;
        if (FAILED(g_device->CreateTexture2D(&copy, nullptr, &g_mirror))) {
            g_mirror = nullptr;
            return;
        }
    }
    ID3D11DeviceContext* context = nullptr;
    g_device->GetImmediateContext(&context);
    if (eye == kLeftEye) {
        context->CopyResource(g_mirror, back);
        g_mirrorValid = true;
    } else if (g_mirrorValid) {
        context->CopyResource(back, g_mirror);
    }
    context->Release();
}

bool CreateSwapchain(UINT width, UINT height, Swapchain& sc) {
    XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
    ci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
    ci.format = g_scFormat;
    ci.sampleCount = 1;
    ci.width = width;
    ci.height = height;
    ci.faceCount = 1;
    ci.arraySize = 1;
    ci.mipCount = 1;
    if (!Check(xrCreateSwapchain(g_session, &ci, &sc.handle), "xrCreateSwapchain"))
        return false;

    uint32_t count = 0;
    xrEnumerateSwapchainImages(sc.handle, 0, &count, nullptr);
    sc.images.assign(count, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
    return Check(xrEnumerateSwapchainImages(sc.handle, count, &count,
                                            reinterpret_cast<XrSwapchainImageBaseHeader*>(sc.images.data())),
                 "xrEnumerateSwapchainImages");
}

// One swapchain per eye plus one for the theater screen, all the size of the game's back buffer.
bool CreateSwapchains(const D3D11_TEXTURE2D_DESC& back) {
    g_scFormat = PickSwapchainFormat(back.Format);
    if (g_scFormat == DXGI_FORMAT_UNKNOWN) {
        Log("No compatible swapchain format for back buffer format %d", back.Format);
        return false;
    }
    for (Swapchain& sc : g_swapchains)
        if (!CreateSwapchain(back.Width, back.Height, sc))
            return false;

    g_scWidth = back.Width;
    g_scHeight = back.Height;
    g_scSourceFormat = back.Format;
    depth3d::SetPictureSize(back.Width, back.Height);
    Log("Swapchains %ux%u format %d (back buffer format %d, %u samples)", back.Width, back.Height, g_scFormat,
        back.Format, back.SampleDesc.Count);
    return true;
}

void HandleSessionState(XrSessionState state) {
    Log("Session state -> %d", state);
    g_sessionState = state;
    if (state == XR_SESSION_STATE_FOCUSED)
        launchreport::Ok(launchreport::kFocused, "the headset shows the game and gives it the controllers (focused)");
    switch (state) {
    case XR_SESSION_STATE_READY: {
        XrSessionBeginInfo bi{XR_TYPE_SESSION_BEGIN_INFO};
        bi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        g_running = Check(xrBeginSession(g_session, &bi), "xrBeginSession");
        if (g_running)
            launchreport::Ok(launchreport::kRunning, "the VR runtime started the session: it's ready for pictures");
        else
            launchreport::Problem(launchreport::kRunning, "the VR runtime wouldn't start the session (xrBeginSession failed)");
        break;
    }
    case XR_SESSION_STATE_STOPPING:
        WaitHandover();
        xrEndSession(g_session);
        g_running = false;
        break;
    case XR_SESSION_STATE_EXITING:
    case XR_SESSION_STATE_LOSS_PENDING:
        // Headset went away (SteamVR closed, etc). Stay out of the way for the rest of this run.
        // (With weapon.txt "relink 1" for a moment only: RelinkStep.)
        g_running = false;
        g_failed = true;
        relink::Lost(g_relink, state == XR_SESSION_STATE_EXITING ? relink::How::kQuit : relink::How::kLost, GetTickCount64());
        break;
    default:
        break;
    }
}

// The runtime's own recenter (spacechange.h): the mod's recenters too once it has taken (RenderFrame), said in the log.
spacechange::State g_spaceChange;

void PollEvents() {
    XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
    XrResult polled = XR_SUCCESS;
    while ((polled = xrPollEvent(g_instance, &event)) == XR_SUCCESS) {
        if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            HandleSessionState(reinterpret_cast<XrEventDataSessionStateChanged*>(&event)->state);
        } else if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) {
            g_running = false, g_failed = true;
            relink::Lost(g_relink, relink::How::kLost, GetTickCount64());
        } else if (event.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING) {
            const auto* change = reinterpret_cast<const XrEventDataReferenceSpaceChangePending*>(&event);
            if (change->session == g_session) {
                const bool flooded = g_spaceChange.flooded;
                g_spaceChange.off = !config::Get().followRecenter;  // ([controllers] follow_recenter=0: none followed)
                const int unfollowed = g_spaceChange.unfollowed;
                const bool ours = spacechange::Note(g_spaceChange, static_cast<int32_t>(change->referenceSpaceType), change->changeTime,
                                                    static_cast<int64_t>(GetTickCount64()));
                if (g_spaceChange.unfollowed == 1 && !unfollowed)
                    Log("Recenter: the VR runtime recentered its own space: the view not recentered with it ([controllers] follow_recenter=0 in "
                        "bf3vr.ini; the right stick's held click and F9 recenter it)");
                else if (ours)
                    Log("Recenter: the VR runtime recentered its own space (its recenter: a long press of the headset's menu button, SteamVR's "
                        "Reset seated position or the like; %d so far): the view recenters with it once that has taken",
                        g_spaceChange.count);
                else if (g_spaceChange.flooded && !flooded)
                    Log("Recenter: the VR runtime moved its own space more than %d times in %d s: not followed any more this run (the right stick's "
                        "held click and F9 still recenter)",
                        spacechange::kFloodCount, static_cast<int>(spacechange::kFloodMs / 1000));
                else if (change->referenceSpaceType != XR_REFERENCE_SPACE_TYPE_LOCAL && g_spaceChange.ignored <= 3)
                    Log("Recenter: the VR runtime moved a space the mod doesn't use (type %d: the play area?): nothing to do",
                        static_cast<int>(change->referenceSpaceType));
            }
        }
        event = {XR_TYPE_EVENT_DATA_BUFFER};
    }
    // (XR_ERROR_INSTANCE_LOST with no loss event: lost for good all the same, nothing kept down from here; said once. With the session stopped (the
    // headset off on a runtime that stops it) neither RenderFrame nor Sync runs, and this is the one call left whose result says so: thrown away, the
    // stick's crouch-and-hold kept Left Ctrl down with bf3 in front after the VR runtime died (the check of d4ec848, finding A). Its usual end,
    // XR_EVENT_UNAVAILABLE, is no loss.)
    if (!g_lostByResult.lost && inputrules::NoteResult(g_lostByResult, static_cast<int>(polled)))
        Log("OpenXR: xrPollEvent says the instance is lost for good, with no loss event (SteamVR crashed, or the headset's link gone?): nothing is kept "
            "held down for it from here");
}

bool KeyPressed(int vk) {
    static bool wasDown[256] = {};
    bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool pressed = down && !wasDown[vk];
    wasDown[vk] = down;
    return pressed;
}

bool GameInFront() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

// Whether a pressed key of the mod's counts. GetAsyncKeyState sees every key on the PC, whatever window has it, so on 2026-11-18 a
// keyboard knocked off the desk (the headset off, the game in front) ran the camera finder (F10: 28 s of beeps) and saved another
// pose lag (F11, five times); F12 is Steam's screenshot key as well, and it started the skeleton finder's scan. Now the player's keys
// (the README's: F8, F9, End, Home, Insert) count only with the game's window in front, as the game's own keys do, and the developer's
// also only with bf3vr.ini [general] dev_keys=1 (config::DevKeys, read at the press: no restart; off by default, on the test PC too).
// A key left alone is said once a launch. F13-F19 (keys no real keyboard has, sent by the test scripts) are not asked here, nor Page Up and
// Page Down: what they change is kept for good, and they go by ViewKeyStep's stricter rule below.
enum class KeyKind { Player, Developer };
bool KeyCounts(int vk, const char* name, KeyKind kind) {
    static bool said[256] = {};
    const char* why = nullptr;
    if (!GameInFront())
        why = "another window is in front (the mod's keys count with the game's window in front)";
    else if (kind == KeyKind::Developer && !config::DevKeys())
        why = "a developer's key, off (bf3vr.ini [general] dev_keys=1 turns them on)";
    if (!why)
        return true;
    if (!said[vk & 0xFF]) {
        said[vk & 0xFF] = true;
        Log("Keys: %s left alone: %s", name, why);
    }
    return false;
}

// Page Up / Page Down (index 0 / 1), once a frame each: true the frame a hold steps the player's view, which is then kept in bf3vr.player.ini over
// every start and update. Not KeyCounts' rule (a press with the game's window in front): inputrules::StepViewKey's, the key held half a second with
// the game's window in front and the VR session focused all through the hold, one step a hold (the integration review of 2026-11-25: a keyboard
// knocked off the desk with the headset just off would have moved the view for good). Focused as SessionFocused has it: the state, the session
// running and frames still begun (the review of the keys' lane, 2026-11-25: with SteamVR gone the state stayed at focused). A refused hold is said once
// a launch for each key and reason, with what the session was doing at that frame.
bool ViewKeyStep(int index, int vk, const char* name) {
    static inputrules::ViewKeyState s_hold[2];
    static bool s_said[2][inputrules::kViewKeyNos] = {};
    const bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    const unsigned long long now = GetTickCount64();
    const bool focused = inputrules::SessionFocused(static_cast<int>(g_sessionState), g_running, g_failed, now, g_lastBegunMs);
    const inputrules::ViewKeyOut out = inputrules::StepViewKey(s_hold[index], now, down, down && GameInFront(), focused);
    const int no = static_cast<int>(out.refused);
    if (no > 0 && no < inputrules::kViewKeyNos && !s_said[index][no]) {
        s_said[index][no] = true;
        if (out.refused == inputrules::ViewKeyNo::kNotFront) {
            Log("Keys: %s left alone: another window is in front (the mod's keys count with the game's window in front)", name);
        } else if (out.refused == inputrules::ViewKeyNo::kNotFocused) {
            char why[200];
            if (g_failed || !g_running)
                sprintf_s(why, "the VR session isn't running (state %d%s)", static_cast<int>(g_sessionState),
                          g_failed ? ", the VR runtime gone or closed: the mod stays out of its way this launch" : ": not started, or stopped");
            else if (g_sessionState != XR_SESSION_STATE_FOCUSED)
                sprintf_s(why, "the VR session isn't focused (state %d: the headset off, the VR runtime's own menu up, or no headset)",
                          static_cast<int>(g_sessionState));
            else if (!g_lastBegunMs)
                sprintf_s(why, "the VR runtime hasn't given a frame yet");
            else
                sprintf_s(why, "the VR runtime has given no frame for %llu ms (a load's stall, or the runtime gone)", now - g_lastBegunMs);
            Log("Keys: %s left alone: %s; Page Up and Page Down step the view only with the headset on, held half a second", name, why);
        } else {
            Log("Keys: %s left alone: let go before half a second; Page Up and Page Down step the view only held 0.5 s with the headset on (a knock of "
                "the keyboard changes nothing)", name);
        }
    }
    return out.step;
}

void PollHotkeys() {
    // Into the headset's view by itself the moment the player's soldier exists (once a launch; F8 still
    // toggles it): pressed after the menu by a script, the game's own hands showed some 5 s more after
    // every load (the user, 2026-10-31: "it's not right away"). Not in the menu: there the doubled window
    // threw the menu's clicks off.
    static bool s_autoStereo = false;
    // Together mode (a VU server): every death brings the deploy screen (spawn point, kit, weapons) back, and its clicks miss in
    // the stereo view. So the flat screen whenever there is no living soldier, the headset's view again at each spawn; F8 still
    // switches in between. (Issue #1.)
    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether) {
        suppresslog::Frame();
        // (and while the server mod says the round is over: the scoreboard and the map's end, issue #7)
        static bool s_alive = false;
        const bool roundOver = posebridge::RoundOver();
        const bool alive = god::PlayerClientSoldier() != 0 && !roundOver;
        if (alive != s_alive) {
            s_alive = alive;
            s_autoStereo = true;
            config::Settings& s = config::Mutable();
            const config::Mode want = alive ? config::Mode::Stereo : config::Mode::Theater;
            if (s.mode != want) {
                s.mode = want;
                ResetEyes();
                Log("Mode -> %s (together: %s)", alive ? "stereo" : "theater",
                    alive ? "spawned, the headset's view"
                          : roundOver ? "the round is over, its end on the flat screen" : "no living soldier, the deploy screen on the flat screen");
            }
        }
        // (The game's menu up: the flat screen to see it on, and back however it closes. menuview.h, #102)
        static menuview::State s_menuView;
        config::Settings& now = config::Mutable();
        const menuview::Do menu = menuview::Step(s_menuView, posebridge::MenuOpen(), alive, now.mode == config::Mode::Theater);
        if (menu != menuview::Do::kNothing) {
            now.mode = menu == menuview::Do::kFlat ? config::Mode::Theater : config::Mode::Stereo;
            ResetEyes();
            Log("Mode -> %s (together: the game's menu %s)", menu == menuview::Do::kFlat ? "theater" : "stereo", menu == menuview::Do::kFlat ? "is up" : "closed");
        }
    } else {
    // (And back on the flat screen in the main menu after a mission: menuflat.h.)
    static menuflat::State s_flat;
    menuflat::In flat;
    flat.nowMs = GetTickCount64();
    flat.on = menuflat::g_on.load(std::memory_order_relaxed);
    flat.eyes = config::Get().mode == config::Mode::Stereo;
    flat.soldier = god::PlayerClientSoldier() != 0;
    flat.world = flat.soldier ? 1 : ground::LevelThere();
    if (!flat.soldier && flat.world == 1) {
        flat.word = menustate::Pointer();
        flat.film = menustate::Film();
        flat.menu = menustate::Up() && !menustate::Paused();
        flat.fov = camera::SourceFov();
    }
    if (menuflat::Step(s_flat, flat)) {
        s_autoStereo = false;
        config::Mutable().mode = config::Mode::Theater;
        ResetEyes();
        Log("Mode -> theater (the main menu after a mission, its own camera %.0f degrees wide: the flat screen, as when the game starts; the next mission's soldier brings the two "
            "eyes back; weapon.txt menuflat 0 leaves them on)", flat.fov * (180.0f / kPi));
    }
    }
    if (!s_autoStereo && god::PlayerClientSoldier()) {
        s_autoStereo = true;
        config::Settings& s = config::Mutable();
        if (s.mode != config::Mode::Stereo) {
            s.mode = config::Mode::Stereo;
            ResetEyes();
            Log("Mode -> stereo (the player's soldier is in: the headset's view at once)");
        }
    }
    const bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    const bool viewButton = input::TakeViewToggle();  // (together mode's right B held: input.cpp)
    if ((KeyPressed(VK_F8) && KeyCounts(VK_F8, "F8", KeyKind::Player)) || viewButton) {
        config::Settings& s = config::Mutable();
        s.mode = s.mode == config::Mode::Stereo ? config::Mode::Theater : config::Mode::Stereo;
        ResetEyes();
        Log("Mode -> %s%s", s.mode == config::Mode::Stereo ? "stereo" : "theater", viewButton ? " (right B held)" : "");
    }
    // F9 or the right stick's click held (input.cpp): recenter. The stick's is taken every frame, F9 or not.
    const bool f9 = KeyPressed(VK_F9) && KeyCounts(VK_F9, "F9", KeyKind::Player);
    if (input::TakeRecenter() || f9 || vrmenu::TakeRecenter())
        g_recenterPending = true;
    if (KeyPressed(VK_F10) && KeyCounts(VK_F10, "F10", KeyKind::Developer))
        finder::Start();
    if (KeyPressed(VK_F7) && KeyCounts(VK_F7, "F7", KeyKind::Developer)) {
        g_swapEyes = !g_swapEyes;
        Log("Eyes %s", g_swapEyes ? "swapped" : "normal");
    }
    // F11: how many frames old the head pose each eye image is submitted with (0-3). The view
    // turn no longer needs its own lag (camera.cpp reads it from each camera), so F11 moved here.
    if (KeyPressed(VK_F11) && KeyCounts(VK_F11, "F11", KeyKind::Developer)) {
        config::Settings& s = config::Mutable();
        s.poseLag = (s.poseLag + 1) % kPoseHistory;
        config::SavePoseLag();
        Log("Pose lag %d frame%s", s.poseLag, s.poseLag == 1 ? "" : "s");
    }
    // F6: hunt for the cull camera (after F10); F5: save the copy being tried.
    if (KeyPressed(VK_F6) && KeyCounts(VK_F6, "F6", KeyKind::Developer))
        camera::ToggleHunt();
    if (KeyPressed(VK_F5) && KeyCounts(VK_F5, "F5", KeyKind::Developer))
        finder::SaveCull();
    camera::UpdateHunt();
    // F1: swing the gun model the other way, if it moves away from the hand. Saved to bf3vr.ini.
    if (KeyPressed(VK_F1) && KeyCounts(VK_F1, "F1", KeyKind::Developer)) {
        config::Mutable().gunFlip = !config::Get().gunFlip;
        config::SaveGunFlip();
        Log("Gun direction %s", config::Get().gunFlip ? "flipped" : "normal");
    }
    camera::SetGunFlip(config::Get().gunFlip);
    // Delete: make the game render a wider field of view, or its own again. Saved to bf3vr.ini alone (a developer's key: never to
    // bf3vr.player.ini, which would keep it over every start and update).
    if (KeyPressed(VK_DELETE) && KeyCounts(VK_DELETE, "Delete", KeyKind::Developer)) {
        config::Settings& s = config::Mutable();
        s.renderFovDeg = s.renderFovDeg > 0.0f ? 0.0f : s.renderFovLastDeg;
        config::SaveRenderFov(false);
        Log("Render FOV %s: saved in bf3vr.ini (a developer's key: bf3vr.player.ini isn't written, and a view kept there by Page Up / Page Down, if any, "
            "is read over this one at the next start)", s.renderFovDeg > 0.0f ? "on" : "off (the game's own)");
    }
    // Page Up / Page Down: with the wider view on, change it (the headset image follows, so the
    // world stays life-size). Otherwise tune the FOV the eye images are shown with until the
    // world looks life-size: showing an image over a wider angle than BF3 drew it stretches it,
    // so a smaller value = less zoomed. Saved to bf3vr.ini and bf3vr.player.ini (an update's zip
    // replaces the first, never the second). Player's keys again (the audit of 2026-11-19): a
    // player with double vision (a Pimax 8KX) fixed it with them, and since c1a7828 they needed
    // dev_keys=1; they only scale the picture. A step only from a key held half a second with
    // the game's window in front and the headset on (ViewKeyStep), so a stray key never moves it;
    // both stepping at one frame (a keyboard lying on both) move nothing (inputrules::ViewKeysStep).
    const bool moreZoom = ViewKeyStep(0, VK_PRIOR, "Page Up");
    const bool lessZoom = ViewKeyStep(1, VK_NEXT, "Page Down");
    const int zoomStep = inputrules::ViewKeysStep(moreZoom, lessZoom);
    if (moreZoom && lessZoom) {
        static bool s_saidBoth = false;
        if (!s_saidBoth) {
            s_saidBoth = true;
            Log("Keys: Page Up and Page Down left alone: both held together (a keyboard lying on them?): neither steps the view; let go of both and hold one");
        }
    }
    if (zoomStep) {
        config::Settings& s = config::Mutable();
        const float step = zoomStep < 0 ? -5.0f : 5.0f;
        const char* key = zoomStep < 0 ? "Page Down" : "Page Up";
        const char* kept = "saved in bf3vr.ini and in bf3vr.player.ini, which is read over bf3vr.ini at every start and kept across updates (delete "
                           "bf3vr.player.ini with the game closed to go back to the mod's own view)";
        // (bf3vr.player.ini not written: bf3vr.ini alone holds it, and with [stereo] pixels_per_tangent, as every release has, its render_fov isn't
        // used at a start: the angle is worked out from [window] size again.)
        const bool sized = s.pixelsPerTangent >= 100.0f && s.windowSize > 0;
        const char* notKept = s.renderFovDeg > 0.0f && sized
                                  ? "saved in bf3vr.ini alone: bf3vr.player.ini couldn't be written (the mod's folder read-only?), and at the next start "
                                    "[stereo] pixels_per_tangent works the angle out from [window] size again, so this view lasts until the game closes"
                                  : "saved in bf3vr.ini alone: bf3vr.player.ini couldn't be written (the mod's folder read-only?), so an update puts the "
                                    "release's view back";
        if (s.renderFovDeg > 0.0f) {
            if (!s.renderFovOwn)
                s.renderFovDeg = lensfitrun::Fov() * 180.0f / kPi;  // (from the angle he sees now, the lens's: lensfitrun.h)
            s.renderFovDeg = s.renderFovLastDeg = std::clamp(s.renderFovDeg + step, 40.0f, 140.0f);
            s.renderFovOwn = true;
            const bool written = config::SaveRenderFov(true);
            Log("Render FOV %.0f deg (%s held with the headset on): %s", s.renderFovDeg, key, written ? kept : notKept);
        } else {
            s.gameVerticalFovDeg = std::clamp(s.gameVerticalFovDeg + step, 20.0f, 150.0f);
            const bool written = config::SaveFov(true);
            Log("Display FOV %.0f deg (%s held with the headset on): %s", s.gameVerticalFovDeg, key, written ? kept : notKept);
        }
    }
    float wideFov = lensfitrun::Fov();  // (bf3vr.ini's, or what the headset's lens needs)
    // weapon.txt "renderfov" (a test): another angle while its line is there, only on top of the wider view (with that off the game draws its own).
    if (const float test = camera::TestFov(); test > 0.0f && wideFov > 0.0f)
        wideFov = test * kPi / 180.0f;
    camera::SetRenderFov(wideFov);
    views::SetDetailBase(wideFov > 0.0f ? config::Get().detailFovDeg : 0.0f);
    scopeview::SetEyesShadowBase(config::Get().shadowMapSize);
    scopeview::SetEyesBlurBase(config::Get().motionBlurPasses);
    // The gun and arms are rescaled only while the world really is drawn wide; with the render
    // camera lost the game draws its own FOV, and the gun has to match it.
    bool wide = wideFov > 0.0f && std::fabs(DrawnFov() - wideFov) < 0.035f;
    wide = wide && !fullcamrun::On();  // (the pod's camera drawn at the game's own angle when enlarged: never told from what is to be widened)
    // The campaign draws the arms and gun at the world's FOV (55); multiplayer at 55 still, whatever the world's (48.5 there, and
    // nothing matched; the engine's first-person view block stays unbuilt in multiplayer, its 70 a constructor's default: issue
    // #11). Matched by [together] first_person_fov there.
    float gameFov = camera::SourceFov();
    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether && config::Get().togetherFirstPersonFovDeg > 0.0f)
        gameFov = config::Get().togetherFirstPersonFovDeg * kPi / 180.0f;
    static float s_saidFov = -1.0f;
    if (wide && std::fabs(gameFov - s_saidFov) > 0.01f) {
        s_saidFov = gameFov;
        Log("First-person FOV: the arms' and gun's matrices matched at %.1f degrees (the world's %.1f), widened to %.1f", gameFov * 57.29578f,
            camera::SourceFov() * 57.29578f, wideFov * 57.29578f);
    }
    skin::SetProjectionFix(wide ? gameFov : 0.0f, tankrun::Narrowed(wideFov));  // (the tank's own zoom: what hangs on the camera drawn as narrow)
    // End: god mode on/off.
    if (KeyPressed(VK_END) && KeyCounts(VK_END, "End", KeyKind::Player))
        god::Toggle();
    // Home: the stream view on or off (the window and OBS: the left eye alone, or both eyes side by side). Saved to
    // bf3vr.ini. Only with the game in front: Home is pressed in other programs' text too.
    if (KeyPressed(VK_HOME) && KeyCounts(VK_HOME, "Home", KeyKind::Player)) {
        config::Mutable().streamView = !streamview::On();
        streamview::SetOn(config::Get().streamView);
        config::SaveStreamView();
    }
    // F16 (sent by tools/drawhunt.ps1): the X button's magazine eject / insert. It inserts even with
    // pouch.txt "xinsert 0", so a scripted run can always put the magazine back.
    if (KeyPressed(VK_F16))
        input::MagazineTap(true);
    // F17 (tools/drawhunt.ps1): 3 s of turning as the stick does, to measure how even it is.
    if (KeyPressed(VK_F17))
        input::StartTurnTest();
    // F18 (tools/drawhunt.ps1): a census of every draw, to find the gun's effects (fire after 2 s).
    if (KeyPressed(VK_F18))
        effects::StartCensus();
    // F19: every draw with something placed at the game's own gun, logged once by its kind.
    if (KeyPressed(VK_F19))
        effects::StartFlashProbe();
    effects::Update();
    // Draw hunt, sent by tools/drawhunt.ps1 on keys no real keyboard has.
    if (KeyPressed(VK_F15))
        skin::HuntStart();
    if (KeyPressed(VK_F13))
        skin::HuntAnswer(true);
    if (KeyPressed(VK_F14))
        skin::HuntAnswer(false);
    // Ctrl + F3: the old look-angle finder, which also sets the yaw's direction (saved): not by accident.
    if (KeyPressed(VK_F3) && ctrl && KeyCounts(VK_F3, "Ctrl+F3", KeyKind::Developer))
        finder::StartAngles();
    // F12: the skeleton finder (F12 is Steam's screenshot key too).
    if (KeyPressed(VK_F12) && KeyCounts(VK_F12, "F12", KeyKind::Developer))
        finder::StartSkeleton();
    // Insert: free hands (the gun in the right hand, the left hand on its own) or the game's own.
    if (KeyPressed(VK_INSERT) && KeyCounts(VK_INSERT, "Insert", KeyKind::Player))
        hands::Toggle();
    // Pause: the skinning research hooks on/off (off by default: they cost frame rate).
    if (KeyPressed(VK_PAUSE) && KeyCounts(VK_PAUSE, "Pause", KeyKind::Developer))
        skin::ToggleResearch();
    // Ctrl + Scroll Lock: the next stereo test mode. Scroll Lock alone once switched the user's session
    // to depth 3D in the headset (halos round the arms, the arms big: 2026-10-31 08:02).
    if (KeyPressed(VK_SCROLL) && ctrl && KeyCounts(VK_SCROLL, "Ctrl+Scroll Lock", KeyKind::Developer)) {
        static const char* kNames[] = {"per-eye views (BF3 draws both eyes each frame)",
                                       "depth 3D (both eyes from each frame and its depth)",
                                       "hybrid (each frame from one eye, the other eye from its depth)",
                                       "alternate eyes", "mono (the same picture to both eyes)", "frozen"};
        g_stereoTest = (g_stereoTest + 1) % kStereoTests;
        Log("Stereo: %s", kNames[g_stereoTest]);
    }
    // The weapon camera sits at a fixed place in bf3.exe, unlike the render cameras, which move
    // in memory and can be stale for a moment.
    {
        uintptr_t address = 0;
        camera::Transform cam;
        if (camera::Resolve(config::GetAim().gameCamera, address) && camera::SafeRead(address, &cam, sizeof(cam)))
        {
            const float forward[3] = {-cam.forward[0], -cam.forward[1], -cam.forward[2]};  // true view direction
            skin::SetCamera(cam.trans, cam.right, cam.up, forward);
        }
    }
    // Ctrl + F4 / Ctrl + F2: the look yaw's / pitch's direction flipped (saved to bf3vr.ini). F4 alone
    // once flipped it in the user's session unnoticed: the game aimed opposite the gun and the view
    // swung twice the gun's turn ("moving the right controller moves my camera", 2026-10-31 08:15).
    if (KeyPressed(VK_F4) && ctrl && KeyCounts(VK_F4, "Ctrl+F4", KeyKind::Developer))
        aim::FlipYaw();
    if (KeyPressed(VK_F2) && ctrl && KeyCounts(VK_F2, "Ctrl+F2", KeyKind::Developer))
        aim::FlipPitch();
    // Stereo mode sets the offset and view turn per frame; in theater it's the shift test or nothing.
    if (config::Get().mode == config::Mode::Theater) {
        camera::SetEyeOffset(0.0f);
        camera::SetViewTurn(nullptr);
    }
}

void FilmRoomMoved();  // (the films' block below: a film's screen placed afresh in the moved room)

// Moves the layer space so its origin is under the headset, facing where the player looks (yaw only).
void Recenter(XrTime time) {
    XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
    if (XR_FAILED(xrLocateSpace(g_viewSpace, g_localSpace, time, &head)) ||
        !(head.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) ||
        !(head.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT))
        return;

    const XrQuaternionf& q = head.pose.orientation;
    float yaw = std::atan2(2.0f * (q.w * q.y + q.x * q.z), 1.0f - 2.0f * (q.x * q.x + q.y * q.y));
    XrPosef origin{{0.0f, std::sin(yaw / 2), 0.0f, std::cos(yaw / 2)}, head.pose.position};

    XrSpace recentered = XR_NULL_HANDLE;
    if (!CreateReferenceSpace(XR_REFERENCE_SPACE_TYPE_LOCAL, origin, recentered))
        return;
    xrDestroySpace(g_space);
    g_space = recentered;
    vrmenu::RoomMoved();
    input::RoomMoved();  // (the hands' steadying: the old room's readings forgotten, or the recenter is taken for a slip of the tracking and slid out)
    pouch::RoomMoved();  // (his body's heading, and with it his shoulders, his belly's magazines and his holsters: turned with the room)
    FilmRoomMoved();  // (a film on its screen: straight ahead of the head again, from the next frame's eyes located in this space)
    ResetEyes();
    headmove::NoteRecentered();
    roofrun::NoteRecentered();  // (a mounted gun in the hands turns with the room: turrethold.h)
    cabinrun::NoteRecentered();  // (he sits in the tank where he sat, the tank turned round him with the room: cabinrules.h)
    g_recenterPending = false;
    // (A scene going on takes its straight ahead again from the head in the room as recentered, at its next scripted camera: in front of the head.)
    sceneview::NewScene(g_scenes);
    g_sceneNumber = g_scenes.number;
    Log("Recentered (yaw %.0f deg)", yaw * 180.0f / kPi);
    g_theaterAsk = true;  // (a recenter on the flat screen brings it in front again too, #93)
}

// Together mode's flat screen (#93): on each way into theater mode (a death, the deploy screen, the round's end, the right B or F8 for the pause
// view) and after a recenter, straight ahead of the head as it is then, at its eyes' height (theaterplace.h). The campaign keeps the recenter's
// ahead, as the original has it. A frame whose head isn't located keeps asking.
void PlaceTheater(XrTime time) {
    const bool together = togetherpolicy::Current() == togetherpolicy::Mode::kTogether;
    const bool theater = config::Get().mode == config::Mode::Theater;
    static bool s_theaterWas = false;
    if (theater && !s_theaterWas)
        g_theaterAsk = true;
    s_theaterWas = theater;
    if (!together) {
        g_theaterPlaced = false;
        return;
    }
    if (!theater || !g_theaterAsk || g_viewSpace == XR_NULL_HANDLE || g_space == XR_NULL_HANDLE)
        return;
    XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
    if (XR_FAILED(xrLocateSpace(g_viewSpace, g_space, time, &head)) || !(head.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) ||
        !(head.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT))
        return;
    const XrQuaternionf& q = head.pose.orientation;
    const XrVector3f& p = head.pose.position;
    theaterplace::Pose placed{};
    if (!theaterplace::InFront({p.x, p.y, p.z}, {q.x, q.y, q.z, q.w}, config::Get().screenDistance, placed))
        return;
    g_theaterPose = {{placed.orientation.x, placed.orientation.y, placed.orientation.z, placed.orientation.w},
                     {placed.position.x, placed.position.y, placed.position.z}};
    g_theaterPlaced = true;
    g_theaterAsk = false;
    Log("Flat screen: placed in front of the head (yaw %.0f deg, %.2f m ahead, at (%.2f %.2f %.2f)), #93",
        theaterplace::YawOf({q.x, q.y, q.z, q.w}) * 180.0f / kPi, config::Get().screenDistance, placed.position.x, placed.position.y,
        placed.position.z);
}

// Copies the game's back buffer into the next image of a swapchain.
// One eye every other frame (weapon.txt "halfeye 1": a test for now, of whether that eye at half rate is bearable: the scope's picture would take its frames): on the frames between, that eye's half of the picture is the one kept from the frame before, and it keeps that frame's pose, so the compositor turns it to where the head is.
std::atomic<bool> g_halfEye{false};
// weapon.txt "forceheadless 1" (a test): frames worked headless with the stand-in on, even while the headset asks for them (SetForceHeadless).
std::atomic<bool> g_forceHeadless{false};
ID3D11Texture2D* g_heldHalf = nullptr;
bool g_heldHalfThere = false, g_heldTurn = false;

// True: this frame's left half is the one before, put back.
bool HoldLeftEye(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc) {
    if (!g_halfEye.load(std::memory_order_relaxed) || desc.SampleDesc.Count > 1) {
        g_heldHalfThere = false;
        return false;
    }
    D3D11_TEXTURE2D_DESC half = desc;
    half.Width = desc.Width / 2;
    half.Usage = D3D11_USAGE_DEFAULT;
    half.BindFlags = 0;
    half.CPUAccessFlags = 0;
    half.MiscFlags = 0;
    half.MipLevels = 1;
    if (g_heldHalf) {
        D3D11_TEXTURE2D_DESC have{};
        g_heldHalf->GetDesc(&have);
        if (have.Width != half.Width || have.Height != half.Height || have.Format != half.Format) {
            g_heldHalf->Release();
            g_heldHalf = nullptr;
            g_heldHalfThere = false;
        }
    }
    if (!g_heldHalf && FAILED(g_device->CreateTexture2D(&half, nullptr, &g_heldHalf)))
        return false;
    g_heldTurn = !g_heldTurn;
    ID3D11DeviceContext* context = nullptr;
    g_device->GetImmediateContext(&context);
    const bool put = g_heldTurn && g_heldHalfThere;
    if (put) {
        context->CopySubresourceRegion(back, 0, 0, 0, 0, g_heldHalf, 0, nullptr);
    } else {
        const D3D11_BOX box{0, 0, 0, half.Width, half.Height, 1};
        context->CopySubresourceRegion(g_heldHalf, 0, 0, 0, 0, back, 0, &box);
        g_heldHalfThere = true;
    }
    context->Release();
    return put;
}

// The view's edge darkened while a vehicle turns ([vehicles] dark_edge), in the headset's own image: width by height for each eye, side by side.
void DarkenEdge(ID3D11Texture2D* target, float width, float height, const XrFovf (&fov)[2]) {
    const float dark = camera::EdgeDark();
    if (!(dark > 0.0f))
        return;
    edgefill::EyeView eyes[2];
    for (int e = 0; e < 2; ++e) {
        const float left = std::tan(fov[e].angleLeft), right = std::tan(fov[e].angleRight), up = std::tan(fov[e].angleUp), down = std::tan(fov[e].angleDown);
        if (!(right - left > 0.01f) || !(up - down > 0.01f))
            return;
        edgefill::EyeView& v = eyes[e];
        v.x = e * width, v.width = width, v.height = height;
        v.perX = width / (right - left), v.perY = height / (up - down);
        v.aheadX = v.x - left * v.perX, v.aheadY = up * v.perY;
    }
    edgefill::Darken(g_device, target, eyes, dark);
}

// eyes: both eyes' fields, when the image is the two side by side.
bool SubmitImage(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, Swapchain& sc, const XrFovf (*eyes)[2] = nullptr) {
    uint32_t index = 0;
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wait.timeout = XR_INFINITE_DURATION;
    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    if (!Check(xrAcquireSwapchainImage(sc.handle, &acquire, &index), "xrAcquireSwapchainImage"))
        return false;
    if (!Check(xrWaitSwapchainImage(sc.handle, &wait), "xrWaitSwapchainImage")) {
        xrReleaseSwapchainImage(sc.handle, &release);
        return false;
    }

    ID3D11DeviceContext* context = nullptr;
    g_device->GetImmediateContext(&context);
    if (desc.SampleDesc.Count > 1)
        context->ResolveSubresource(sc.images[index].texture, 0, back, 0, g_scFormat);
    else
        context->CopyResource(sc.images[index].texture, back);
    context->Release();
    if (eyes)
        DarkenEdge(sc.images[index].texture, desc.Width * 0.5f, static_cast<float>(desc.Height), *eyes);

    return Check(xrReleaseSwapchainImage(sc.handle, &release), "xrReleaseSwapchainImage");
}

XrFovf GameFov();

// Depth 3D: both eyes from this frame's picture and BF3's depth (depth3d.cpp). Until a depth
// buffer has been found, the picture goes to both eyes as it is (flat).
// bias: as depth3d::DepthModel's (outside -1..1, depth3d.txt decides).
bool SubmitDepth3D(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, float ipd, float bias = 2.0f) {
    uint32_t index[2] = {};
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wait.timeout = XR_INFINITE_DURATION;
    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    int acquired = 0;
    for (; acquired < 2; ++acquired) {
        Swapchain& sc = g_swapchains[acquired];
        if (!Check(xrAcquireSwapchainImage(sc.handle, &acquire, &index[acquired]), "xrAcquireSwapchainImage"))
            break;
        if (!Check(xrWaitSwapchainImage(sc.handle, &wait), "xrWaitSwapchainImage")) {
            xrReleaseSwapchainImage(sc.handle, &release);
            break;
        }
    }
    bool ok = acquired == 2;
    if (ok) {
        // A point at distance d moves sideways by (eye offset) * scale / d in clip space, half
        // that in picture widths; the left eye sees it moved right. scale = 1 / tan(half width).
        float scale = 1.0f / std::tan(GameFov().angleRight);
        float shift = 0.25f * ipd * scale * (g_swapEyes ? -1.0f : 1.0f);
        depth3d::Eye eyes[2] = {{g_swapchains[kLeftEye].images[index[kLeftEye]].texture, shift},
                                {g_swapchains[kRightEye].images[index[kRightEye]].texture, -shift}};
        depth3d::DepthModel model;
        camera::ProjectionDepth(model.nearPlane, model.depthScale);
        model.bias = bias;
        ID3D11DeviceContext* context = nullptr;
        g_device->GetImmediateContext(&context);
        if (depth3d::Render(g_device, back, g_scFormat, eyes, model)) {
            // The desktop window shows the left eye as the headset gets it.
            if (config::Get().mirrorOneEye && desc.SampleDesc.Count == 1)
                context->CopyResource(back, eyes[depth3d::MirrorEye()].target);
        } else {
            for (const depth3d::Eye& e : eyes) {
                if (desc.SampleDesc.Count > 1)
                    context->ResolveSubresource(e.target, 0, back, 0, g_scFormat);
                else
                    context->CopyResource(e.target, back);
            }
        }
        context->Release();
    }
    for (int e = 0; e < acquired; ++e)
        Check(xrReleaseSwapchainImage(g_swapchains[e].handle, &release), "xrReleaseSwapchainImage");
    return ok;
}

// With the headset idle SteamVR asks for no frames, so nothing is drawn for it. The depth-3D eyes
// are then still made, into textures of our own (g_previewEyes), and one is shown on the desktop:
// the 3D can be checked by screenshot with nobody wearing the headset.
void PreviewDepth3D(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc) {
    if (desc.SampleDesc.Count > 1)
        return;
    for (ID3D11Texture2D*& eye : g_previewEyes) {
        if (eye)
            continue;
        D3D11_TEXTURE2D_DESC td = desc;
        td.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
        td.BindFlags = D3D11_BIND_RENDER_TARGET;
        td.MiscFlags = 0;
        td.CPUAccessFlags = 0;
        td.Usage = D3D11_USAGE_DEFAULT;
        if (desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM || FAILED(g_device->CreateTexture2D(&td, nullptr, &eye))) {
            eye = nullptr;
            return;
        }
    }
    float scale = 1.0f / std::tan(GameFov().angleRight);
    float shift = 0.25f * 0.064f * scale * (g_swapEyes ? -1.0f : 1.0f);  // a typical eye distance
    depth3d::Eye eyes[2] = {{g_previewEyes[kLeftEye], shift}, {g_previewEyes[kRightEye], -shift}};
    depth3d::DepthModel model;
    camera::ProjectionDepth(model.nearPlane, model.depthScale);
    if (!depth3d::Render(g_device, back, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, eyes, model))
        return;
    ID3D11DeviceContext* context = nullptr;
    g_device->GetImmediateContext(&context);
    context->CopyResource(back, g_previewEyes[depth3d::MirrorEye()]);
    context->Release();
}

XrSwapchainSubImage FullImage(const Swapchain& sc) {
    XrSwapchainSubImage sub{};
    sub.swapchain = sc.handle;
    sub.imageRect = {{0, 0}, {static_cast<int32_t>(g_scWidth), static_cast<int32_t>(g_scHeight)}};
    return sub;
}

// One eye's part of a side-by-side image: its half, or of a loading screen (loadeye.h) the middle half, the same for both.
XrSwapchainSubImage HalfImage(const Swapchain& sc, int eye) {
    const int width = static_cast<int>(g_scWidth), height = static_cast<int>(g_scHeight);
    const loadeye::Rect part = g_loadPicture ? loadeye::MiddleRect(width, height) : loadeye::HalfRect(width, height, eye == kRightEye ? 1 : 0);
    XrSwapchainSubImage sub{};
    sub.swapchain = sc.handle;
    sub.imageRect = {{part.x, part.y}, {part.width, part.height}};
    return sub;
}

// The game renders a symmetric frustum from its own FOV setting, not the headset's.
// Telling the compositor exactly what was rendered lets it place the image correctly.
// With the wider view on, that's the angle the game really drew the last frame with: when the
// render camera was lost (2026-10-30, after the opening ride) the game drew its own 55 degrees,
// and showing that over the wide angle magnified everything 1.8x (blurry, gun and arms big).
// sideBySide: the picture holds both eyes side by side, each half of it.
// The same for a picture of one eye's width and height in pixels (GameFov's math: the swapchain's size with a session, the back buffer's
// without one, DrawNoHeadset).
XrFovf GameFovFor(float width, float height) {
    const config::Settings& s = config::Get();
    float fullV = s.gameVerticalFovDeg * kPi / 180.0f;
    if (s.renderFovDeg > 0.0f) {
        float rendered = DrawnFov();
        fullV = rendered > 0.0f ? rendered : lensfitrun::Fov();
    }
    float halfV = fullV * 0.5f;
    float halfH = std::atan(std::tan(halfV) * width / height);
    return {-halfH, halfH, halfV, -halfV};
}
XrFovf GameFov(bool sideBySide) {
    float width = sideBySide ? g_scWidth / 2.0f : static_cast<float>(g_scWidth);  // one eye's part
    return GameFovFor(width, static_cast<float>(g_scHeight));
}
XrFovf GameFov() {
    return GameFov(g_sideBySide);
}

// One eye's field as the layer is told it, given the centred one (GameFov's). A picture drawn centred has that field, the same for both eyes. Drawn off-centre (weapon.txt "offcentre":
// views.cpp moves each eye's window in its own plane by a share of its width and height, the left eye's to the left, the right eye's to the right), each eye has four angles of its
// own, made here from the very numbers the game's projection was made from: told the centred field, the headset would show the whole world that share of the picture away from where
// it is.
XrFovf EyeFov(int eye, const XrFovf& centred) {
    // (A loading screen is one picture for both eyes, its middle straight ahead of each: the centred field, whatever the views are set to.)
    float right = 0.0f, up = 0.0f;
    if (!g_sideBySide || g_loadPicture || !views::OffCentre(eye, right, up))
        return centred;
    const float w = std::tan(centred.angleRight), h = std::tan(centred.angleUp);
    return {std::atan(w * (2.0f * right - 1.0f)), std::atan(w * (2.0f * right + 1.0f)), std::atan(h * (2.0f * up + 1.0f)), std::atan(h * (2.0f * up - 1.0f))};
}

struct FrameLayers {
    XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};
    XrCompositionLayerProjection projection{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    XrCompositionLayerProjectionView views[2] = {{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
                                                 {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
    XrCompositionLayerQuad laser[2] = {{XR_TYPE_COMPOSITION_LAYER_QUAD}, {XR_TYPE_COMPOSITION_LAYER_QUAD}};  // the menu laser's beam and dot (MenuLaser)
    XrCompositionLayerQuad hint{XR_TYPE_COMPOSITION_LAYER_QUAD};  // (the line under a film's screen, always the second)
    // The game's own layer, the line under a film, a message over it (buzzpanel.h; its layer is its own), the menus' (vrmenu.h; likewise).
    const XrCompositionLayerBaseHeader* list[8] = {};
    uint32_t count = 0;
};

void BuildTheater(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, FrameLayers& out) {
    Swapchain& sc = g_swapchains[kTheater];
    if (!SubmitImage(back, desc, sc))
        return;
    const config::Settings& s = config::Get();
    out.quad.space = g_space;
    out.quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    out.quad.subImage = FullImage(sc);
    out.quad.pose = {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -s.screenDistance}};
    if (g_theaterPlaced)  // (together mode: in front of the head as it was when the flat screen came up, #93)
        out.quad.pose = g_theaterPose;
    out.quad.size = {s.screenWidth, s.screenWidth * g_scHeight / g_scWidth};
    out.list[0] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&out.quad);
    out.count = 1;
}

// The menu laser (#105, #20; flatlaser.h): its beam and dot as quads over the flat screen, from one small picture of a round spot (the beam takes a strip
// of its middle). The picture is the same every frame: made into each of the swapchain's images once. Off for the rest of the game if the headset ever
// refuses a frame that had it (g_laserOff, said in the log).
Swapchain g_laserChain;
bool g_laserReady = false;
std::atomic<bool> g_laserOff{false};
constexpr UINT kLaserSize = 32;

bool PrepareLaser() {
    if (g_laserReady)
        return true;
    if (g_laserOff || !CreateSwapchain(kLaserSize, kLaserSize, g_laserChain)) {
        g_laserOff = true;
        return false;
    }
    const bool bgr = g_scFormat == DXGI_FORMAT_B8G8R8A8_UNORM || g_scFormat == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    uint8_t pixels[kLaserSize * kLaserSize * 4];
    for (UINT y = 0; y < kLaserSize; ++y)
        for (UINT x = 0; x < kLaserSize; ++x) {
            const float dx = x + 0.5f - kLaserSize * 0.5f, dy = y + 0.5f - kLaserSize * 0.5f;
            const float a = std::clamp(kLaserSize * 0.5f - std::sqrt(dx * dx + dy * dy), 0.0f, 1.0f);  // (a round spot, its edge smoothed over a pixel)
            const float colour[3] = {0.55f, 0.85f, 1.0f};  // (premultiplied, as OpenXR takes it)
            uint8_t* p = pixels + 4 * (y * kLaserSize + x);
            for (int c = 0; c < 3; ++c)
                p[bgr ? 2 - c : c] = static_cast<uint8_t>(colour[c] * a * 255.0f + 0.5f);
            p[3] = static_cast<uint8_t>(a * 255.0f + 0.5f);
        }
    ID3D11DeviceContext* context = nullptr;
    g_device->GetImmediateContext(&context);
    for (const XrSwapchainImageD3D11KHR& image : g_laserChain.images)
        context->UpdateSubresource(image.texture, 0, nullptr, pixels, kLaserSize * 4, 0);
    context->Release();
    g_laserReady = true;
    Log("Menu laser: on the flat screen, the right controller's beam and a dot where it points (together menu_laser=1)");
    return true;
}

// After BuildTheater, together mode: the beam and the dot into out, when the right controller is tracked and the head located at displayTime.
void MenuLaser(FrameLayers& out, XrTime displayTime) {
    if (out.count != 1 || togetherpolicy::Current() != togetherpolicy::Mode::kTogether || !config::Get().togetherMenuLaser || g_laserOff ||
        g_viewSpace == XR_NULL_HANDLE)
        return;
    XrPosef aim;
    XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
    if (!input::AimPose(aim) || XR_FAILED(xrLocateSpace(g_viewSpace, g_space, displayTime, &head)) || !(head.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT))
        return;
    const XrPosef& sp = out.quad.pose;
    const flatlaser::Laser l = flatlaser::Make({aim.position.x, aim.position.y, aim.position.z}, {aim.orientation.x, aim.orientation.y, aim.orientation.z, aim.orientation.w},
                                               {sp.position.x, sp.position.y, sp.position.z}, {sp.orientation.x, sp.orientation.y, sp.orientation.z, sp.orientation.w},
                                               out.quad.size.width, out.quad.size.height, {head.pose.position.x, head.pose.position.y, head.pose.position.z});
    if (!l.beam.on || !PrepareLaser())
        return;
    uint32_t index = 0;
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wait.timeout = XR_INFINITE_DURATION;
    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    if (!Check(xrAcquireSwapchainImage(g_laserChain.handle, &acquire, &index), "xrAcquireSwapchainImage (menu laser)"))
        return;
    const bool waited = Check(xrWaitSwapchainImage(g_laserChain.handle, &wait), "xrWaitSwapchainImage (menu laser)");
    if (!Check(xrReleaseSwapchainImage(g_laserChain.handle, &release), "xrReleaseSwapchainImage (menu laser)") || !waited)
        return;
    const flatlaser::Quad* quads[2] = {&l.beam, &l.dot};
    for (const flatlaser::Quad* q : quads) {
        if (!q->on)
            continue;
        XrCompositionLayerQuad& layer = out.laser[out.count - 1];
        layer = {XR_TYPE_COMPOSITION_LAYER_QUAD};
        layer.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
        layer.space = g_space;
        layer.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
        layer.subImage.swapchain = g_laserChain.handle;
        // (the beam: a strip down the spot's middle, wholly inside it; the dot: all of it)
        layer.subImage.imageRect = q == &l.beam ? XrRect2Di{{static_cast<int32_t>(kLaserSize / 2 - 2), 4}, {4, static_cast<int32_t>(kLaserSize - 8)}}
                                                : XrRect2Di{{0, 0}, {static_cast<int32_t>(kLaserSize), static_cast<int32_t>(kLaserSize)}};
        layer.pose = {{q->turn.x, q->turn.y, q->turn.z, q->turn.w}, {q->at.x, q->at.y, q->at.z}};
        layer.size = {q->width, q->height};
        out.list[out.count++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&layer);
    }
}

// A frame with the laser refused: the laser off for good, so the flat screen goes on without it.
void LaserRefused(const FrameLayers& layers, bool ended) {
    if (ended || layers.count < 2 || g_laserOff.exchange(true))
        return;
    Log("Menu laser: the headset refused a frame with it: off for the rest of the game (the cursor still follows the controller)");
}

// The edge carried this much further than the headset's own field (degrees): what's left of the picture's lag on the head still turns it away from the view.
constexpr float kFillSpare = 6.0f;

// Where the picture goes in its eye's part of the bigger image: as far from each side as the headset's field and the spare reach past the picture's own edge, the picture's sharpness kept.
edgefill::Layout FillLayout(const D3D11_TEXTURE2D_DESC& desc, const XrFovf* field) {
    edgefill::Layout l;
    l.pictureWidth = static_cast<int>(desc.Width / 2);
    l.pictureHeight = static_cast<int>(desc.Height);
    const XrFovf drawn = GameFov(true);
    const float perX = l.pictureWidth * 0.5f / std::tan(drawn.angleRight), perY = l.pictureHeight * 0.5f / std::tan(drawn.angleUp);
    auto past = [](float angle, float per, int half) {
        const float reach = std::min(std::fabs(angle) + kFillSpare * kPi / 180.0f, 75.0f * kPi / 180.0f);
        return std::max(0, static_cast<int>(std::tan(reach) * per) - half) + 8;
    };
    int width = 0, height = 0;
    for (int e = 0; e < 2; ++e) {
        l.pictureX[e] = past(field[e].angleLeft, perX, l.pictureWidth / 2);
        l.pictureY[e] = past(field[e].angleUp, perY, l.pictureHeight / 2);
        width = std::max(width, l.pictureX[e] + past(field[e].angleRight, perX, l.pictureWidth / 2));
        height = std::max(height, l.pictureY[e] + past(field[e].angleDown, perY, l.pictureHeight / 2));
    }
    l.eyeWidth = (l.pictureWidth + width + 1) & ~1;
    l.eyeHeight = (l.pictureHeight + height + 1) & ~1;
    return l;
}

// That image's swapchain, once.
bool PrepareFill(const D3D11_TEXTURE2D_DESC& desc, const XrView* views) {
    if (g_fillBroken)
        return false;
    if (g_fillChain.handle)
        return true;
    const XrFovf field[2] = {views[kLeftEye].fov, views[kRightEye].fov};
    const edgefill::Layout l = FillLayout(desc, field);
    if (!CreateSwapchain(static_cast<UINT>(l.eyeWidth * 2), static_cast<UINT>(l.eyeHeight), g_fillChain)) {
        if (g_fillChain.handle)
            xrDestroySwapchain(g_fillChain.handle);
        g_fillChain = {};
        g_fillBroken = true;
        Log("Edge fill: no swapchain of %dx%d: black round the picture", l.eyeWidth * 2, l.eyeHeight);
        return false;
    }
    g_fillLayout = l;
    Log("Edge fill: %dx%d for both eyes, the picture %dx%d in each at (%d, %d) and (%d, %d)", l.eyeWidth * 2, l.eyeHeight, l.pictureWidth, l.pictureHeight, l.pictureX[0], l.pictureY[0], l.pictureX[1], l.pictureY[1]);
    return true;
}

XrFovf FilledFov(int eye);

// The picture and its filled edge into the next image.
bool SubmitFilled(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc) {
    uint32_t index = 0;
    XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wait.timeout = XR_INFINITE_DURATION;
    XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    if (!Check(xrAcquireSwapchainImage(g_fillChain.handle, &acquire, &index), "xrAcquireSwapchainImage"))
        return false;
    if (!Check(xrWaitSwapchainImage(g_fillChain.handle, &wait), "xrWaitSwapchainImage")) {
        xrReleaseSwapchainImage(g_fillChain.handle, &release);
        return false;
    }
    if (!edgefill::Draw(g_device, back, desc, g_fillChain.images[index].texture, g_fillLayout))
        g_fillBroken = true;  // (the image goes out as it is this once)
    const XrFovf fields[2] = {FilledFov(kLeftEye), FilledFov(kRightEye)};
    DarkenEdge(g_fillChain.images[index].texture, static_cast<float>(g_fillLayout.eyeWidth), static_cast<float>(g_fillLayout.eyeHeight), fields);
    return Check(xrReleaseSwapchainImage(g_fillChain.handle, &release), "xrReleaseSwapchainImage");
}

// One eye's part of that image, as angles from the head: the picture's own scale carried out to its sides.
XrFovf FilledFov(int eye) {
    const edgefill::Layout& l = g_fillLayout;
    const XrFovf drawn = GameFov(true);
    const float perX = l.pictureWidth * 0.5f / std::tan(drawn.angleRight), perY = l.pictureHeight * 0.5f / std::tan(drawn.angleUp);
    const float cx = l.pictureX[eye] + l.pictureWidth * 0.5f, cy = l.pictureY[eye] + l.pictureHeight * 0.5f;
    return {std::atan(-cx / perX), std::atan((l.eyeWidth - cx) / perX), std::atan(cy / perY), std::atan(-(l.eyeHeight - cy) / perY)};
}

// weapon.txt "fillshot n", the headset idle: the filled image made into a texture of our own, and written to eye_fill.bmp, to look at. With the field the headset reports (or, never having been
// told, this headset's).
void FilmFill(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, const XrView* views) {
    constexpr float kDeg = kPi / 180.0f;
    XrFovf field[2] = {{-59.3f * kDeg, 50.1f * kDeg, 49.1f * kDeg, -60.4f * kDeg}, {-50.4f * kDeg, 59.1f * kDeg, 49.9f * kDeg, -59.6f * kDeg}};
    if (std::fabs(views[kLeftEye].fov.angleLeft) > 52.0f * kDeg) {
        field[0] = views[kLeftEye].fov;
        field[1] = views[kRightEye].fov;
    }
    const edgefill::Layout l = FillLayout(desc, field);
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(l.eyeWidth * 2);
    td.Height = static_cast<UINT>(l.eyeHeight);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = desc.Format;
    td.SampleDesc = {1, 0};
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D* target = nullptr;
    if (FAILED(g_device->CreateTexture2D(&td, nullptr, &target)))
        return;
    const bool drawn = edgefill::Draw(g_device, back, desc, target, l);
    const bool written = drawn && depth3d::SaveNow(g_device, target, L"eye_fill.bmp");
    Log("Edge fill: filmed %ux%u: %s", td.Width, td.Height, written ? "eye_fill.bmp" : "failed");
    target->Release();
    edgefill::Reset();  // (holds the target otherwise)
}

// The projection layer: each eye's latest image with the pose it was rendered for, and the field it was drawn with: one centred field for both, or each eye's own (EyeFov).
// One picture over the whole window, the game drawing no eyes: a loading screen's (loadeye.h: in the left eye's image, side by side; each eye would get its
// middle half, the centred field) or the depth 3D path's (the first frames: the whole window in each eye's own image, its centred field). With the eyes'
// pictures asked off-centre (a Pimax's own field, weapon.txt offcentre): each eye handed its own part of it instead, the field an eye drawn off-centre has
// (offcentre.h WholeWindowEye), as its own pictures are; told the centred field, such a headset shows each eye that far aside (the Pimax player's loading
// screen after a death, doubled, 2026-12-18). Each eye's field and image set here; said as it begins (each time: whole: false while the eyes are drawn),
// changes and ends. False: none asked, or the eyes drawn (every other headset: as ever). shared: the picture is in the left eye's image (a loading screen's).
bool WholeWindowParts(bool whole, bool shared, const XrFovf& wholeFov, XrFovf (&eyeFov)[2], XrSwapchainSubImage (&sub)[2]) {
    static offcentre::Crop s_said[2] = {};
    static bool s_saidOn = false;
    if (!whole) {
        s_saidOn = false;
        return false;
    }
    float right[2] = {}, up[2] = {};
    offcentre::Crop crop[2];
    bool on = views::AskedWindow(kLeftEye, right[0], up[0]) && views::AskedWindow(kRightEye, right[1], up[1]);
    if (on) {
        const XrFovf eye = GameFov(true);  // one eye's own field: its half of the window, side by side
        for (int i = 0; i < 2 && on; ++i)
            on = offcentre::WholeWindowEye(std::tan(wholeFov.angleRight), std::tan(wholeFov.angleUp), static_cast<int>(g_scWidth), static_cast<int>(g_scHeight),
                                           std::tan(eye.angleRight), std::tan(eye.angleUp), right[i], up[i], crop[i]);
    }
    const auto same = [](const offcentre::Crop& a, const offcentre::Crop& b) { return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height; };
    if (on != s_saidOn || (on && !(same(crop[0], s_said[0]) && same(crop[1], s_said[1])))) {
        if (on)
            Log("Headset: one picture over the whole window (the game draws no eyes: %s): each eye handed its own part of it, as an eye drawn off-centre sees "
                "the world: left eye x %d to %d, y %d to %d; right eye x %d to %d, y %d to %d (of %u x %u)",
                shared ? "a loading screen" : "the first frames, depth 3D", crop[0].x, crop[0].x + crop[0].width, crop[0].y, crop[0].y + crop[0].height, crop[1].x,
                crop[1].x + crop[1].width, crop[1].y, crop[1].y + crop[1].height, g_scWidth, g_scHeight);
        else
            Log("Headset: one picture over the whole window: each eye handed the whole of it again");
        s_saidOn = on;
        s_said[0] = crop[0], s_said[1] = crop[1];
    }
    if (!on)
        return false;
    for (int i = 0; i < 2; ++i) {
        eyeFov[i] = {crop[i].left, crop[i].right, crop[i].up, crop[i].down};
        sub[i] = {};
        sub[i].swapchain = g_swapchains[shared ? kLeftEye : i].handle;
        sub[i].imageRect = {{crop[i].x, crop[i].y}, {crop[i].width, crop[i].height}};
    }
    return true;
}

void BuildProjection(FrameLayers& out) {
    XrFovf fov = GameFov();
    XrFovf eyeFov[2] = {EyeFov(kLeftEye, fov), EyeFov(kRightEye, fov)};
    XrSwapchainSubImage wholeParts[2] = {};
    const bool parts = WholeWindowParts((!g_sideBySide || g_loadPicture) && !g_fillActive, g_sideBySide, GameFov(false), eyeFov, wholeParts);
    // Said whenever the eyes are told fields of their own, those change, or they go back to the one centred field: the four half-angles of each eye as the headset is told them.
    {
        static XrFovf s_told[2] = {};
        static bool s_own = false;
        const auto same = [](const XrFovf& a, const XrFovf& b) { return a.angleLeft == b.angleLeft && a.angleRight == b.angleRight && a.angleUp == b.angleUp && a.angleDown == b.angleDown; };
        const bool own = !same(eyeFov[0], fov) || !same(eyeFov[1], fov);
        if (own != s_own || (own && !(same(eyeFov[0], s_told[0]) && same(eyeFov[1], s_told[1])))) {
            constexpr float kToDegrees = 180.0f / kPi;
            if (own)
                Log("Headset: each eye's picture handed over with its own field (drawn off-centre): left eye %.2f/%.2f/%.2f/%.2f, right eye %.2f/%.2f/%.2f/%.2f (left/right/up/down, degrees)",
                    eyeFov[0].angleLeft * kToDegrees, eyeFov[0].angleRight * kToDegrees, eyeFov[0].angleUp * kToDegrees, eyeFov[0].angleDown * kToDegrees, eyeFov[1].angleLeft * kToDegrees, eyeFov[1].angleRight * kToDegrees,
                    eyeFov[1].angleUp * kToDegrees, eyeFov[1].angleDown * kToDegrees);
            else
                Log("Headset: both eyes' pictures handed over with the one centred field again: %.2f/%.2f/%.2f/%.2f (left/right/up/down, degrees)", fov.angleLeft * kToDegrees,
                    fov.angleRight * kToDegrees, fov.angleUp * kToDegrees, fov.angleDown * kToDegrees);
            s_own = own;
            s_told[0] = eyeFov[0], s_told[1] = eyeFov[1];
        }
    }
    for (int i = 0; i < 2; ++i) {
        out.views[i].pose = g_eyePose[i];
        out.views[i].fov = eyeFov[i];
        out.views[i].subImage = parts ? wholeParts[i] : g_sideBySide ? HalfImage(g_swapchains[kLeftEye], i) : FullImage(g_swapchains[i]);
        if (g_fillActive) {
            out.views[i].fov = FilledFov(i);
            out.views[i].subImage = {};
            out.views[i].subImage.swapchain = g_fillChain.handle;
            out.views[i].subImage.imageRect = {{i * g_fillLayout.eyeWidth, 0}, {g_fillLayout.eyeWidth, g_fillLayout.eyeHeight}};
        }
    }
    out.projection.space = g_space;
    out.projection.viewCount = 2;
    out.projection.views = out.views;
    out.list[0] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&out.projection);
    out.count = 1;
}

// The eyes as last located (BuildStereo): a film's screen is placed by them (PlaceFilmScreen, only by this frame's), and the headless frames
// take their field of view from them (never their place or turn: a standing level head, BuildStereo).
XrView g_lastViews[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
bool g_haveLastViews = false;

// ---- The game's films (filmwatch.h; docs\research\films.md) ----
// Told from play every frame, the screen or not: one picture a frame over the whole window is a film's. With weapon.txt "filmscreen 1" (off by
// default) the headset gets it on a screen in the room, placed where the head faced as it began (or, begun with the headset not asking or its frames
// worked headless, at the first frame of it the headset asks for; again after a recenter), both eyes the same picture; the window shows it too.
filmwatch::State g_film;
filmsign::State g_filmSign;  // (with the switch on: by the game's own word too, filmsign.h)
std::atomic<bool> g_filmScreen{false}, g_filmHint{true};
double g_filmHintSince = -1.0;  // the clock when the skip's line first stood under a film (filmhint.h: once a launch, never set back)
std::atomic<float> g_filmDistance{filmwatch::kDistance}, g_filmWidth{filmwatch::kWidth};
filmwatch::Pose g_filmPose;
filmwatch::Placing g_filmPlacing;  // g_filmPose taken for this film (filmwatch.h PlaceNow: only from the head located for the frame it's taken in)
const char* g_filmPlaceWhen = "";  // for the log: when it's taken
int g_filmShownFrames = 0;         // this film's frames the headset got on the screen
// This frame's eyes located from the headset (BuildStereo: the headset asking for the frame, the frame not worked headless): g_lastViews are this
// frame's, not the last ones seen minutes ago. Set false each frame before the eyes are built.
bool g_viewsLocatedNow = false;

double FilmClockMs() {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return 1000.0 * static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
}

// The screen placed where the head faces now, from the eyes located for this very frame (filmwatch.h PlaceNow). False when it isn't placed now: it
// keeps the place it has, or (none yet: the headset not asking for this frame, or the frame worked headless) waits for a frame the headset asks for.
bool PlaceFilmScreen() {
    static float s_distance = 0.0f;
    const float distance = g_filmDistance.load(std::memory_order_relaxed);
    if (g_filmPlacing.placed && distance != s_distance) {
        filmwatch::Forget(g_filmPlacing);  // (the word's distance changed live in a film: placed again by it)
        g_filmPlaceWhen = "again by its new distance";
    }
    s_distance = distance;
    if (!filmwatch::PlaceNow(g_filmPlacing, g_viewsLocatedNow && g_haveLastViews))
        return false;
    const XrPosef& l = g_lastViews[kLeftEye].pose;
    const XrPosef& r = g_lastViews[kRightEye].pose;
    const float head[3] = {(l.position.x + r.position.x) * 0.5f, (l.position.y + r.position.y) * 0.5f, (l.position.z + r.position.z) * 0.5f};
    const float eyes[2][4] = {{l.orientation.x, l.orientation.y, l.orientation.z, l.orientation.w}, {r.orientation.x, r.orientation.y, r.orientation.z, r.orientation.w}};
    float turn[4];
    filmwatch::MiddleTurn(eyes[0], eyes[1], turn);  // (a headset whose eyes are turned outward: neither eye's own yaw)
    g_filmPose = filmwatch::ScreenPose(head, turn, distance);
    return true;
}

// The screen's place in the log (with the switch on), as it's taken.
void LogFilmScreen() {
    if (!g_filmScreen.load(std::memory_order_relaxed))
        return;
    const float distance = g_filmDistance.load(), width = g_filmWidth.load();
    Log("Film: its screen placed %s: %.1f m away, %.1f m across (%.0f degrees), %.0f degrees left of the room's straight ahead, its middle at the head's "
        "height (%.2f m)",
        g_filmPlaceWhen, distance, width, filmwatch::WidthDegrees(distance, width), filmwatch::Yaw(g_filmPose.orientation) * 57.2957795f,
        g_filmPose.position[1]);
}

// The room's space recentered (Recenter): a film's screen is placed afresh, straight ahead of the head in the moved room, at the next frame the
// headset asks for (its old numbers in the moved space would have carried it as far again off to the side).
void FilmRoomMoved() {
    filmwatch::Forget(g_filmPlacing);
    g_filmPlaceWhen = "again after a recenter";
    g_loadPlaced = false;  // (a loading screen's place likewise: BuildStereo)
    podrun::RoomMoved();   // (and the jet's targeting pod's screen)
}

// Each frame, at Present: the frame just finished told by its pictures (overlay.h LastFramePictures). counting: per-eye stereo with the right eye drawn
// at the left, the only time the count means anything; soldier: in a level. (With the switch off the game's word isn't asked: the count alone, as ever.)
// flat, between: filmsign.h In (the flat view of a launch's first level, and the switch from it to per-eye play).
void FilmStep(bool counting, bool soldier, bool flat = false, bool between = false) {
    filmwatch::Why why = filmwatch::Why::kNone;
    const bool screen = g_filmScreen.load(std::memory_order_relaxed);
    const filmsign::Game word = screen ? filmrun::Read() : filmsign::Game::kUnknown;
    const filmwatch::Change change = filmsign::Step(g_filmSign, g_film, {counting, soldier, word, overlay::LastFramePictures(), FilmClockMs(), flat, between}, &why);
    filmrun::SetOnScreen(g_film.on && screen);
    if (change == filmwatch::Change::kStarted) {
        launchreport::Film(true);
        g_filmShownFrames = 0;
        if (!g_filmSign.resumed)  // (the same film a moment on: its screen stays where it was)
            filmwatch::Forget(g_filmPlacing);
        g_filmPlaceWhen = "as it began";
        const bool placed = PlaceFilmScreen() || g_filmPlacing.placed;
        if (!placed)
            g_filmPlaceWhen = "at the first frame of it the headset asked for";
        Log("Film: a film plays: the game draws one picture a frame over its whole window, not the two eyes (%d frames in %.1f s so far); %s", g_film.frames,
            (FilmClockMs() - g_film.since) / 1000.0,
            !screen ? "the headset gets the window as it always has (weapon.txt filmscreen 1 puts it on a screen in the room)"
            : placed ? "on a screen in the room for the headset, both eyes the same picture"
                     : "its screen goes where the head faces at the first frame of it the headset asks for (this frame's head not located: the headset not "
                       "asking for frames, or the frame worked headless)");
        if (placed)
            LogFilmScreen();
        if (screen)
            Log("Film: told by %s%s", g_filmSign.byGame ? "the game's own word, at its first picture" : "the pictures alone",
                g_filmSign.byMenu    ? " (no soldier and no word of the game's: the menus' own film)"
                : !g_filmSign.byGame ? (word == filmsign::Game::kNone ? " (the game's word says no film: please report this line)" : "")
                : filmrun::MaySkip() ? "; the right stick's click skips it"
                                     : "; the game lets nobody skip this one");
    } else if (change == filmwatch::Change::kEnded) {
        launchreport::Film(false);
        streamview::FilmOver();
        char shown[200] = "";
        if (screen && g_filmShownFrames)
            std::snprintf(shown, sizeof(shown), "; the headset had it on its screen for %d frames", g_filmShownFrames);
        else if (screen)
            std::snprintf(shown, sizeof(shown), "; none of its frames went to the headset's screen (the headset not asking for frames, or the frames worked headless)");
        Log("Film: over after %.1f s (%d frames of one picture): %s%s", (FilmClockMs() - g_film.since) / 1000.0, g_film.frames,
            why == filmwatch::Why::kTwoPictures   ? "the level's two eyes drawn again"
            : why == filmwatch::Why::kNoFilmFrames ? "no film frame for half a second (a load, or black)"
            : why == filmwatch::Why::kGameSaysOver ? "the game says it's over"
                                                   : "the eyes' views no longer the game's split screen, or the level gone",
            shown);
    }
    overlay::SetFilm(g_film.on && screen);
}

// Each eye's picture made for its own lens (lensfitrun.h), from the eyes as the headset just gave them. Eyes turned apart (a Valve Index's 5 degrees outward each): both pictures
// are drawn with one turn, the head's own, the middle of the two; the left eye's was taken for it before, 5 degrees to the left of where he looks and short of the
// right lens's side. False: not fitted (weapon.txt "lensfit 0", or an "offcentre" of its own).
bool FitLenses(XrView (&views)[2]) {
    if (!lensfitrun::On())
        return false;
    lensfit::Eye eyes[2];
    for (int e = 0; e < 2; ++e) {
        const XrFovf& f = views[e].fov;
        const XrQuaternionf& q = views[e].pose.orientation;
        eyes[e] = {f.angleLeft, f.angleRight, f.angleUp, f.angleDown, {q.x, q.y, q.z, q.w}};
    }
    float head[4];
    if (lensfitrun::SetEyes(eyes, head))
        views[0].pose.orientation = views[1].pose.orientation = {head[0], head[1], head[2], head[3]};
    return true;
}

// The same in every frame that has no eyes of its own to locate: the flat view (the menus, a launch's first minutes), and with the headset lying on the desk, asking for no frames.
// So the game's window is as big as the lenses need before a level is drawn, whenever the headset is put on. From the head itself, not the room: how the eyes sit in the headset is
// known with nothing tracked.
void LocateLenses(XrTime displayTime) {
    XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
    locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    locate.displayTime = displayTime;
    locate.space = g_viewSpace;
    XrViewState state{XR_TYPE_VIEW_STATE};
    XrView views[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
    uint32_t count = 0;
    if (XR_SUCCEEDED(xrLocateViews(g_session, &locate, &state, 2, &count, views)) && count == 2 && (state.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT))
        FitLenses(views);
}

// The head located for this frame in the flat view (BuildTheater needs none): only for a film's screen to be placed by.
void LocateFilmHead(XrTime displayTime) {
    XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
    locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    locate.displayTime = displayTime;
    locate.space = g_space;
    XrViewState state{XR_TYPE_VIEW_STATE};
    XrView views[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
    uint32_t count = 0;
    if (XR_FAILED(xrLocateViews(g_session, &locate, &state, 2, &count, views)) || !(state.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT))
        return;
    g_lastViews[0] = views[0], g_lastViews[1] = views[1];
    g_haveLastViews = true;
    g_viewsLocatedNow = true;
}

// The skip's line under a film that may be skipped, for its first seconds (filmhint.h): a second layer, its picture painted once.
void AddFilmHint(float filmTall, FrameLayers& out) {
    const double now = FilmClockMs();
    if (g_hintBroken || !filmhint::Shown(g_filmHint.load(std::memory_order_relaxed), filmrun::Skippable(), g_filmHintSince, now))
        return;
    if (!g_hintChain.handle) {
        const std::vector<uint32_t> picture = filmhint::Paint();
        uint32_t index = 0;
        XrSwapchainImageAcquireInfo acquire{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wait.timeout = XR_INFINITE_DURATION;
        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        g_hintBroken = picture.empty() || !CreateSwapchain(filmhint::kPixelsWide, filmhint::kPixelsTall, g_hintChain) ||
                       !Check(xrAcquireSwapchainImage(g_hintChain.handle, &acquire, &index), "xrAcquireSwapchainImage");
        if (!g_hintBroken) {
            g_hintBroken = !Check(xrWaitSwapchainImage(g_hintChain.handle, &wait), "xrWaitSwapchainImage");
            if (!g_hintBroken) {
                ID3D11DeviceContext* context = nullptr;
                g_device->GetImmediateContext(&context);
                context->UpdateSubresource(g_hintChain.images[index].texture, 0, nullptr, picture.data(), filmhint::kPixelsWide * 4, 0);
                context->Release();
            }
            if (!Check(xrReleaseSwapchainImage(g_hintChain.handle, &release), "xrReleaseSwapchainImage"))
                g_hintBroken = true;
        }
        if (g_hintBroken) {
            Log("Film: the line under the film (how to skip it) can't be made: none is shown");
            return;
        }
    }
    if (g_filmHintSince < 0.0) {
        g_filmHintSince = now;
        Log("Film: \"%s\" stands under it for %.0f s (once a launch)", filmhint::kText, filmhint::kShownMs / 1000.0);
    }
    float across = 0.0f, tall = 0.0f;
    const filmwatch::Pose p = filmhint::Place(g_filmPose, filmTall, g_filmWidth.load(std::memory_order_relaxed), across, tall);
    out.hint = {XR_TYPE_COMPOSITION_LAYER_QUAD};
    out.hint.space = g_space;
    out.hint.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    out.hint.subImage.swapchain = g_hintChain.handle;
    out.hint.subImage.imageRect = {{0, 0}, {filmhint::kPixelsWide, filmhint::kPixelsTall}};
    out.hint.pose.orientation = {p.orientation[0], p.orientation[1], p.orientation[2], p.orientation[3]};
    out.hint.pose.position = {p.position[0], p.position[1], p.position[2]};
    out.hint.size = {across, tall};
    out.list[1] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&out.hint);
    out.count = 2;
}

// The film on its screen: the window's picture into the theater swapchain (the back buffer's size, made with the eyes'), all of it on a quad layer at
// the screen's place, sized so the film's part (filmwatch.h FilmRect) is the screen's width: the black beside the film stays dark round it, and
// whatever the game anchors to the window's edges over a film is still there, not cut. Both eyes the same picture. Nothing else of the level: the
// game draws none of it while a film plays. False: the layers are left as they were (the eyes, or the flat view's screen, whose picture is this one).
bool BuildFilm(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, FrameLayers& out) {
    const bool copied = out.count && config::Get().mode != config::Mode::Stereo;  // (BuildTheater's, this frame: the same swapchain)
    // (Placed here when the film began with no head located for its frame, or after a recenter: from this frame's head, located just now.)
    if (PlaceFilmScreen())
        LogFilmScreen();
    if (!g_filmPlacing.placed)
        return false;
    Swapchain& sc = g_swapchains[kTheater];
    if (!sc.handle || (!copied && !SubmitImage(back, desc, sc)))
        return false;
    float across = 0.0f, tall = 0.0f;
    if (!filmwatch::ScreenSize(static_cast<int>(g_scWidth), static_cast<int>(g_scHeight), g_filmWidth.load(std::memory_order_relaxed), across, tall))
        return false;
    out.quad = {XR_TYPE_COMPOSITION_LAYER_QUAD};
    out.quad.space = g_space;
    out.quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    out.quad.subImage.swapchain = sc.handle;
    out.quad.subImage.imageRect = {{0, 0}, {static_cast<int32_t>(g_scWidth), static_cast<int32_t>(g_scHeight)}};
    out.quad.pose.orientation = {g_filmPose.orientation[0], g_filmPose.orientation[1], g_filmPose.orientation[2], g_filmPose.orientation[3]};
    out.quad.pose.position = {g_filmPose.position[0], g_filmPose.position[1], g_filmPose.position[2]};
    out.quad.size = {across, tall};
    out.list[0] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&out.quad);
    out.count = 1;
    ++g_filmShownFrames;
    AddFilmHint(tall, out);
    return true;
}

// ---- Going Hunting's targeting pod on its screen (podscreen.h, podrun.h; weapon.txt "podscreen 1", the default) ----
XrSwapchain g_podImage = XR_NULL_HANDLE;  // the swapchain the screen's last picture went into (null: none this sitting)
XrFovf g_eyesTold[2] = {};                // the eyes' fields as the headset was last told them, for their last picture held on (BuildStereo)

// The screen's layer in place of the eyes': the game's one picture (the back buffer, all of it) into the theater's swapchain, or with fresh false the last
// one there again, both eyes the same, at its place in the room. Nothing to hand over yet (no place, no picture): no layer.
void BuildPodScreen(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, FrameLayers& out, bool fresh) {
    const XrVector3f &l = g_lastViews[kLeftEye].pose.position, &r = g_lastViews[kRightEye].pose.position;
    const float eyes[3] = {(l.x + r.x) * 0.5f, (l.y + r.y) * 0.5f, (l.z + r.z) * 0.5f};
    podscreen::Pose pose;
    float width = 0.0f;
    if (!podrun::Place(g_viewsLocatedNow && g_haveLastViews ? eyes : nullptr, pose, width))
        return;
    Swapchain& sc = g_swapchains[kTheater];
    if (fresh) {
        const bool taken = sc.handle && SubmitImage(back, desc, sc);
        podrun::NoteHanded(taken);
        if (taken)
            g_podImage = sc.handle;
    }
    if (!sc.handle || g_podImage != sc.handle)
        return;
    out.quad = {XR_TYPE_COMPOSITION_LAYER_QUAD};
    out.quad.space = g_space;
    out.quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
    out.quad.subImage = FullImage(sc);
    out.quad.pose.orientation = {pose.orientation[0], pose.orientation[1], pose.orientation[2], pose.orientation[3]};
    out.quad.pose.position = {pose.position[0], pose.position[1], pose.position[2]};
    out.quad.size = {width, podscreen::HeightOf(width, static_cast<int>(g_scWidth), static_cast<int>(g_scHeight))};
    out.list[0] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&out.quad);
    out.count = 1;
}

// The window meanwhile: the pod's picture fitted in, as a film's; black for the few frames of a switch (neither two eyes side by side nor one stretched).
void PodWindow(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc) {
    if (podrun::Show() == podscreen::Show::kScreen) {
        streamview::DrawFilm(g_device, back, 0, 0, static_cast<int>(desc.Width), static_cast<int>(desc.Height));
        return;
    }
    ID3D11RenderTargetView* target = nullptr;
    if (FAILED(g_device->CreateRenderTargetView(back, nullptr, &target)))
        return;
    ID3D11DeviceContext* context = nullptr;
    g_device->GetImmediateContext(&context);
    const float black[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    context->ClearRenderTargetView(target, black);
    context->Release();
    target->Release();
}

// ---- The game's loading screens (loadeye.h) ----
// Once a Present, the frame's pictures counted (overlay::NewFrame) and the frame not handed over yet: whether this very frame is a loading screen, for
// both eyes to get whole. The count means something only in per-eye stereo with the right eye drawn at the left, in a window it counts in.
void LoadStep(IDXGISwapChain* swap) {
    const bool asked = g_loadEye.load(std::memory_order_relaxed);
    if (!asked && !g_load.on) {
        g_load = {};
        return;
    }
    int width = 0, height = 0;
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(&back)))) {
        D3D11_TEXTURE2D_DESC desc;
        back->GetDesc(&desc);
        back->Release();
        width = static_cast<int>(desc.Width), height = static_cast<int>(desc.Height);
    }
    const bool counting = asked && config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestViews && views::RightEyeAtLeft() &&
                          loadeye::Counts(width, height);
    const double now = FilmClockMs();
    loadeye::Why why = loadeye::Why::kNone;
    const loadeye::Change change = loadeye::Step(g_load, counting, god::PlayerClientSoldier() != 0, overlay::LastFramePictures(), now, &why);
    if (change == loadeye::Change::kStarted) {
        g_loadPlaced = false;
        const loadeye::Rect part = loadeye::MiddleRect(width, height);
        Log("Loading screen: shown whole from this frame on: the game has drawn neither eye for %.2f s (%d frames) and has no soldier; both eyes get the "
            "middle of the window's %dx%d picture, %dx%d from %d, and so does the window (weapon.txt loadeye 1)",
            (now - g_load.runFrom) / 1000.0, g_load.runFrames, width, height, part.width, part.height, part.x);
    } else if (change == loadeye::Change::kEnded) {
        Log("Loading screen: over after %.1f s, the last %.1f s of it (%d frames) shown whole: %s", g_load.runMs / 1000.0, (now - g_load.shownFrom) / 1000.0,
            g_load.shownFrames,
            why == loadeye::Why::kPicture   ? "the game draws the eyes again, each its own half from this frame on"
            : why == loadeye::Why::kSoldier ? "the soldier is there with neither eye drawn yet, each its own half again"
            : asked                         ? "the eyes' views no longer the game's split screen side by side"
                                            : "switched off (loadeye 0, or no line)");
    }
}

// ---- The head replay (build\headtest.txt; headtest.h) ----
// With nobody in the headset, a made-up head in place of the located one (or of the headless frames' eyes), just before the filter, so everything after it is the code as played: the filter and
// its lead, the poses published, the look angles, the game's cameras, the rows turned at draw, the pose by draw, the layer. The file is looked at every 300 ms and read when it changes; with no
// file, or "off" in it, nothing here runs but that look and a flag tested. It never acts while the session is focused (somebody is wearing the headset): said once, and nothing replayed.
struct HeadReplay {
    headtest::Config config, next;  // the motion asked for or running; one that waits for the running one to ease out
    bool wanted = false, haveNext = false;
    bool running = false;    // its base taken: the head is being replaced
    XrTime start = 0;        // the display time it began at
    headtest::Pose base;     // the head as it was then: its turn (the left eye's, as the filter takes it) and the middle between the eyes
    double eyeAt[2][3] = {};  // each eye from that middle, in the head's own frame: their own spacing kept
    headtest::Turn eyeTurn[2];  // and each eye's turn from the head's
    uint32_t frame = 0;
    bool thisFrame = false;  // this frame's head is the made-up one: its line is owed
    double ms = 0.0, msWas = 0.0;  // this frame's display time from the start, and the last frame's
    headtest::Pose truth, truthWas, located;
    double locatedAt = 0.0;      // the time this frame's head is located for, seconds from the start, and which frame it is: the made-up head's turn rate is asked for the same
    uint32_t locatedFrame = 0;
    bool haveWas = false;
    headtest::Second second;
    ULONGLONG secondAt = 0;
    ULONGLONG lastAt = 0;  // (GetTickCount64) when the head was last replaced: "Head rough" is the made-up head's meanwhile
} g_replay;
XrTime g_frameShownAt = 0;  // this frame's display time as the runtime gave it (the head is located for it, plus "poseahead")

// The head's own turn rate this frame as it is given (BuildStereo: the runtime's, for the headset itself in the room's space; under a head replay the made-up head's), for
// weapon.txt "poserate" (FilterViews): radians a second, a vector along the turn's axis. Not given: a headless frame's stood-in eyes have none, or the runtime had none.
struct HeadRate {
    bool given = false;
    XrVector3f rate{};
} g_headRate;
// What FilterViews made of this frame beside the picture's pose. The head as the aim's limit and the walk's direction take it while a pose candidate is on (g_facingSplit:
// "poseadapt" or "poserate"): the located turn through the fixed filter's two low-passes and no lead, so nothing a candidate does to the picture's pose shakes the game's look
// yaw or where the soldier walks. With neither on they take the picture's own pose, as before. And how the picture's pose was made this frame, with the size of the rate it was
// carried by (degrees a second), for the head replay's line.
XrQuaternionf g_facing{0.0f, 0.0f, 0.0f, 1.0f};
bool g_facingSplit = false;
headtest::By g_poseBy = headtest::kByFixed;
double g_poseRate = 0.0;
// The two meters that run whenever a picture is handed over, with somebody in the headset too (headtest.h; BuildStereo), a line a second each: the world's turn (the
// pose the headset is told against the cameras the picture's own uploads carried) and the edge (the picture's pose against the head as located for the frame it is
// shown in).
headtest::WorldSecond g_worldSecond;
headtest::EdgeSecond g_edgeSecond;
ULONGLONG g_metersLogged = 0;
// One picture's world turn, degrees: by the view build most of its main-view uploads carried, by its last before the first eye's picture went out, by its first
// (under 0: none to go by); whether they carried more than one build.
struct WorldTurn {
    double most = -1.0, last = -1.0, first = -1.0;
    bool mixed = false;
};

// The head of a pair of eyes: the left eye's turn, the middle between them.
headtest::Pose HeadOf(const XrPosef& left, const XrPosef& right) {
    headtest::Pose p;
    p.turn = {left.orientation.x, left.orientation.y, left.orientation.z, left.orientation.w};
    p.place[0] = (static_cast<double>(left.position.x) + right.position.x) / 2.0;
    p.place[1] = (static_cast<double>(left.position.y) + right.position.y) / 2.0;
    p.place[2] = (static_cast<double>(left.position.z) + right.position.z) / 2.0;
    return p;
}

// A file beside the DLL, or at a full path.
std::string BesideDll(const char* name) {
    if (name[0] == '\\' || name[0] == '/' || (name[0] && name[1] == ':'))
        return name;
    char path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&HeadOf), &self);
    GetModuleFileNameA(self, path, MAX_PATH);
    std::string folder(path);
    folder.erase(folder.find_last_of("\\/") + 1);
    return folder + name;
}

// A file's text, whole. False: not there, or still being written (the open isn't shared).
bool ReadWhole(const std::string& path, std::string& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return false;
    out.clear();
    char block[4096];
    for (size_t n = 0; (n = fread(block, 1, sizeof(block), f)) > 0;)
        out.append(block, n);
    fclose(f);
    if (out.size() >= 3 && out.compare(0, 3, "\xEF\xBB\xBF") == 0)
        out.erase(0, 3);  // (a byte order mark)
    return true;
}

// The motion running eased back to the head as it was, from now: asked to stop, or another waits.
void EaseReplayOut() {
    const double now = g_replay.ms * 1e-3;
    if (now < g_replay.config.seconds)
        g_replay.config.seconds = now;
}

// headtest.txt looked at every 300 ms, read again whole when it changes (as recoilrun.cpp reads recoil.txt).
void PollHeadTest() {
    static FILETIME s_written{};
    static ULONGLONG s_looked = 0;
    static bool s_read = false, s_there = false;
    const ULONGLONG now = GetTickCount64();
    if (s_read && now - s_looked < 300)
        return;
    s_looked = now;
    static const std::string path = BesideDll("headtest.txt");
    WIN32_FILE_ATTRIBUTE_DATA info{};
    const bool there = GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &info) != 0;
    if (s_read && there == s_there && (!there || CompareFileTime(&info.ftLastWriteTime, &s_written) == 0))
        return;
    std::string text;
    if (there && !ReadWhole(path, text))
        return;  // still being written: read at the next look
    const bool first = !s_read;
    s_read = true, s_there = there, s_written = info.ftLastWriteTime;
    if (first) {
        // One that was there before the game is a run's leftover (its script killed before it could delete it): somebody may be about to put the headset on.
        if (there)
            Log("Head test: build\\headtest.txt was there before the game started (a run's leftover): not acted on");
        return;
    }
    headtest::Config c = headtest::Parse(text.c_str());
    if (c.kind == headtest::Kind::kTrack) {
        std::string rows;
        if (!ReadWhole(BesideDll(c.trackFile.c_str()), rows) || !headtest::ParseTrack(rows.c_str(), c)) {
            Log("Head test: no track of two rows or more in %s: nothing replayed", c.trackFile.c_str());
            c = headtest::Config{};
        } else if (!c.locatedFile.empty() && (!ReadWhole(BesideDll(c.locatedFile.c_str()), rows) || !headtest::ParseLocated(rows.c_str(), c))) {
            // (The located head's own rows beside the track: without them it is the true head, with "predict" and "noise" as the file says.)
            Log("Head test: no located rows of two or more in %s: the located head is made from the track itself", c.locatedFile.c_str());
        }
    }
    if (!c.Moves()) {
        g_replay.haveNext = false;
        if (g_replay.running) {
            EaseReplayOut();
            Log("Head test: off (headtest.txt %s): the head eases back to where it was", there ? "says so" : "deleted");
        } else if (g_replay.wanted) {
            g_replay.wanted = false;
            camera::SetDrawnDetail(false);
            Log("Head test: off before it began (headtest.txt %s)", there ? "says so" : "deleted");
        }
        return;
    }
    camera::SetDrawnDetail(true);  // (each view build keeps its camera for the lines from here on)
    if (g_replay.running) {
        // The one running eases out first, so the head never jumps; this one starts from the head as it is then.
        g_replay.next = c;
        g_replay.haveNext = true;
        EaseReplayOut();
        Log("Head test: another motion asked for: the one running eases out first");
    } else {
        g_replay.config = c;
        g_replay.wanted = true;
    }
}

// The made-up head into this frame's eyes, in place of what was located (or the headless frames' eyes), before the filter. locatedFor: the time the eyes are located for.
void ReplayHead(XrView* views, XrTime locatedFor, bool headless) {
    g_replay.thisFrame = false;
    // Somebody in the headset: never. Said once; the file has to change before anything is replayed again.
    if (g_sessionState == XR_SESSION_STATE_FOCUSED) {
        Log("Head test: the headset's session is focused (state 5: somebody is wearing it): %s",
            g_replay.running ? "the replay stopped at once, the head is the headset's own again" : "nothing is replayed");
        if (g_replay.running)
            g_poseFilterFresh = true;  // (the real head taken at once, not glided to)
        g_replay.wanted = g_replay.running = g_replay.haveNext = false;
        camera::SetDrawnDetail(false);
        return;
    }
    if (!g_replay.running) {
        // The head as it is now: where the motion starts from and goes back to. Each eye as it sits on it.
        g_replay.base = HeadOf(views[kLeftEye].pose, views[kRightEye].pose);
        const headtest::Turn inverse = headtest::Inverse(g_replay.base.turn);
        for (int e = 0; e < 2; ++e) {
            const XrPosef& p = views[e].pose;
            const double from[3] = {p.position.x - g_replay.base.place[0], p.position.y - g_replay.base.place[1], p.position.z - g_replay.base.place[2]};
            headtest::Rotate(inverse, from, g_replay.eyeAt[e]);
            g_replay.eyeTurn[e] = headtest::Mul(inverse, {p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w});
        }
        g_replay.running = true;
        g_replay.start = g_frameShownAt;
        g_replay.frame = 0;
        g_replay.ms = 0.0;
        g_replay.second.Clear();
        g_replay.secondAt = GetTickCount64();
        const headtest::Angles a = headtest::ToAngles(g_replay.base.turn);
        Log("Head test: started (%s): %s; from the head at yaw %.2f pitch %.2f roll %.2f, %.0f %.0f %.0f mm", headless ? "frames worked headless, nothing handed to the headset" : "frames handed to the headset",
            headtest::Describe(g_replay.config).c_str(), a.yaw, a.pitch, a.roll, g_replay.base.place[0] * 1000.0, g_replay.base.place[1] * 1000.0, g_replay.base.place[2] * 1000.0);
    }
    // Handed to the headset (not headless), the eyes given are the headset's own: a hand's width from where it lay as the replay began, somebody has picked it up. Stopped at once, as when
    // the session focuses, which only comes once it is on the head. (Headless, nothing is handed to the headset: whoever puts it on sees no picture of the game's.)
    if (!headless) {
        const headtest::Pose own = HeadOf(views[kLeftEye].pose, views[kRightEye].pose);
        const double moved = std::sqrt((own.place[0] - g_replay.base.place[0]) * (own.place[0] - g_replay.base.place[0]) + (own.place[1] - g_replay.base.place[1]) * (own.place[1] - g_replay.base.place[1]) +
                                       (own.place[2] - g_replay.base.place[2]) * (own.place[2] - g_replay.base.place[2]));
        if (moved > 0.05) {
            Log("Head test: the headset itself has moved %.0f cm since the replay began (picked up?): the replay stopped at once, the head is the headset's own again", moved * 100.0);
            g_poseFilterFresh = true;
            g_replay.wanted = g_replay.running = g_replay.haveNext = false;
            camera::SetDrawnDetail(false);
            return;
        }
    }
    const double shown = static_cast<double>(g_frameShownAt - g_replay.start) * 1e-9, located = static_cast<double>(locatedFor - g_replay.start) * 1e-9;
    if (headtest::Over(g_replay.config, shown)) {
        char line[512];
        if (g_replay.second.frames > 0) {
            g_replay.second.Line(line, sizeof(line));
            Log("%s", line);
        }
        Log("Head test: ended after %.1f s: the head is back where it was", g_replay.config.seconds);
        g_replay.running = false;
        g_replay.wanted = g_replay.haveNext;
        if (g_replay.haveNext) {
            g_replay.config = g_replay.next;  // (it starts at the next frame, from the head as it is then)
            g_replay.haveNext = false;
        } else {
            camera::SetDrawnDetail(false);
        }
        return;
    }
    g_replay.haveWas = g_replay.frame > 0;
    g_replay.msWas = g_replay.ms;
    g_replay.truthWas = g_replay.truth;
    g_replay.ms = shown * 1000.0;
    g_replay.truth = headtest::HeadAt(g_replay.config, g_replay.base, shown);
    g_replay.locatedAt = located;
    g_replay.locatedFrame = g_replay.frame;
    g_replay.located = headtest::LocatedAt(g_replay.config, g_replay.base, located, g_replay.frame++);
    for (int e = 0; e < 2; ++e) {
        double at[3];
        headtest::Rotate(g_replay.located.turn, g_replay.eyeAt[e], at);
        const headtest::Turn turn = headtest::Mul(g_replay.located.turn, g_replay.eyeTurn[e]);
        views[e].pose.orientation = {static_cast<float>(turn.x), static_cast<float>(turn.y), static_cast<float>(turn.z), static_cast<float>(turn.w)};
        views[e].pose.position = {static_cast<float>(g_replay.located.place[0] + at[0]), static_cast<float>(g_replay.located.place[1] + at[1]),
                                  static_cast<float>(g_replay.located.place[2] + at[2])};
    }
    g_replay.thisFrame = true;
    g_replay.lastAt = GetTickCount64();
}

// This frame's line and the second's sums (headtest.h). filtered: this frame's eyes after the filter. shown: the pose the picture handed over this frame was drawn with (the layer's; headless, as
// it would be), age poses old, told how; named: by the picture's own main view, and then the camera is that very picture's; else poseId is the pose it is taken to have, and the camera the
// newest build turned by that pose. world: how far that pose stands from the cameras the picture's own uploads carried.
void NoteReplayFrame(const XrView* filtered, const XrPosef* shown, uint32_t age, headtest::How how, bool named, uint32_t poseId, const WorldTurn& world) {
    headtest::Frame f;
    f.world = world.most, f.worldLast = world.last, f.worldFirst = world.first;
    f.mixed = world.mixed;
    f.ms = g_replay.ms;
    f.truth = g_replay.truth;
    f.located = g_replay.located;
    f.filtered = HeadOf(filtered[kLeftEye].pose, filtered[kRightEye].pose);
    f.picture = HeadOf(shown[kLeftEye], shown[kRightEye]);
    f.age = age;
    f.how = how;
    f.pose = poseId;
    // The head the aim's limit and the walk took this frame, and how the filter made this frame's pose.
    f.smooth = g_facingSplit ? headtest::Turn{g_facing.x, g_facing.y, g_facing.z, g_facing.w} : f.filtered.turn;
    f.by = g_poseBy;
    f.rate = g_poseRate;
    camera::DrawnCamera drawn;
    f.cameraOwn = named && camera::DrawnCameraNamed(drawn);
    f.haveCamera = f.cameraOwn || (!named && camera::DrawnCameraOfPose(poseId, drawn));
    if (f.haveCamera) {
        f.camera = headtest::RowsAngles(drawn.rows);
        f.game = headtest::RowsAngles(drawn.gameRows);
        for (int i = 0; i < 3; ++i) {
            f.gamePlace[i] = drawn.gamePlace[i];
            f.cameraPlace[i] = drawn.gamePlace[i] + drawn.move[i];  // (in floats, as views.cpp adds it)
            f.moveMm[i] = drawn.move[i] * 1000.0;
        }
        f.look = drawn.look;
        f.lookYaw = drawn.lookYaw * (180.0 / headtest::kPi);
        f.handYaw = drawn.handYaw * (180.0 / headtest::kPi);
        f.pose = drawn.poseId;
        f.build = drawn.build;
    }
    const double seconds = (g_replay.ms - g_replay.msWas) * 1e-3;
    const double speed = g_replay.haveWas && seconds > 0.0 ? headtest::Between(g_replay.truthWas.turn, g_replay.truth.turn) / seconds : 0.0;
    g_replay.second.Add(headtest::Slide(f.picture.turn, f.truth.turn), speed, age, named);
    char line[900];
    if (g_replay.ms * 1e-3 < g_replay.config.logSeconds) {
        headtest::FrameLine(f, line, sizeof(line));
        Log("%s", line);
    }
    if (const ULONGLONG now = GetTickCount64(); now - g_replay.secondAt >= 1000) {
        g_replay.secondAt = now;
        g_replay.second.Line(line, sizeof(line));
        Log("%s", line);
        g_replay.second.Clear();
    }
}

// weapon.txt "posefilter hz", "placefilter hz" (camera.h): the head as located, its turn and its place each through two one-pole low-passes, both eyes alike, before anything's made from it:
// the picture, the layer's pose and the hands' reference all go by the same, so the compositor still takes the world to where the head really is. A jump (a recenter, tracking found again) starts afresh.
void FilterViews(XrView* views, XrTime time) {
    static bool s_have = false;
    static XrQuaternionf s_turn[2] = {};
    static XrVector3f s_place[2] = {};
    static XrTime s_time = 0;
    const float turnHz = camera::PoseTry(0), placeHz = camera::PoseTry(1);
    const XrQuaternionf q = views[kLeftEye].pose.orientation;
    const XrVector3f a = views[kLeftEye].pose.position, b = views[kRightEye].pose.position;
    const XrVector3f centre{(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
    const float seconds = s_have ? std::clamp(static_cast<float>(time - s_time) / 1e9f, 0.0f, 0.1f) : 0.0f;
    s_time = time;
    auto apart = [](const XrVector3f& p, const XrVector3f& r) { return std::sqrt((p.x - r.x) * (p.x - r.x) + (p.y - r.y) * (p.y - r.y) + (p.z - r.z) * (p.z - r.z)); };
    const bool fresh = !s_have || g_poseFilterFresh;
    g_poseFilterFresh = false;
    static XrQuaternionf s_turnWas{};
    static XrVector3f s_speed{};  // the filtered turn's, radians a second about the room's axes, smoothed
    static XrQuaternionf s_rawWas{};
    static XrVector3f s_rawRate{};  // the located head's own, the same way, lightly smoothed ("poseadapt", below)
    if (fresh || AngleBetween(q, s_turn[1]) > 40.0f || turnHz <= 0.0f) {
        s_turn[0] = s_turn[1] = s_turnWas = q;
        s_speed = {};
    }
    if (fresh) {
        s_rawWas = q;
        s_rawRate = {};
    }
    if (fresh || apart(centre, s_place[1]) > 0.25f || placeHz <= 0.0f)
        s_place[0] = s_place[1] = centre;
    s_have = true;
    auto towards = [](const XrQuaternionf& from, XrQuaternionf to, float share) {
        if (from.x * to.x + from.y * to.y + from.z * to.z + from.w * to.w < 0.0f)
            to = {-to.x, -to.y, -to.z, -to.w};
        XrQuaternionf r{from.x + (to.x - from.x) * share, from.y + (to.y - from.y) * share, from.z + (to.z - from.z) * share, from.w + (to.w - from.w) * share};
        const float n = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
        return n > 0.0f ? XrQuaternionf{r.x / n, r.y / n, r.z / n, r.w / n} : from;
    };
    // weapon.txt "poseadapt" (camera.h). The fixed filter holds a fast head's picture back by its own delay (two low-passes at 6 Hz: 53 ms, 26 degrees at 500 a second) and the fixed lead, by a
    // speed that's slow to learn, makes that up only in a steady turn: in a quick swing the picture trails the head and then runs past it, and its edge comes far into view (the user's black corners
    // on a head shaken left and right, 2026-11-12). So the cut-off rises with the located head's own speed: the same filter on a still head, all but none on a fast one.
    const float adaptMs = camera::PoseTry(camera::kPoseAdapt);
    static float s_period = 1.0f / 72.0f, s_age = 1.0f;  // a frame's length, and how many frames old the pictures' poses have been lately
    if (seconds > 0.004f && seconds < 0.02f)
        s_period += (seconds - s_period) * 0.1f;
    s_age += (std::clamp(static_cast<float>(g_drawnAge), 1.0f, 3.0f) - s_age) * 0.1f;
    if (seconds > 0.0f) {
        const XrQuaternionf w{-s_rawWas.x, -s_rawWas.y, -s_rawWas.z, s_rawWas.w};
        XrQuaternionf step{q.w * w.x + q.x * w.w + q.y * w.z - q.z * w.y, q.w * w.y - q.x * w.z + q.y * w.w + q.z * w.x, q.w * w.z + q.x * w.y - q.y * w.x + q.z * w.w,
                           q.w * w.w - q.x * w.x - q.y * w.y - q.z * w.z};
        if (step.w < 0.0f)
            step = {-step.x, -step.y, -step.z, -step.w};
        const float share = 1.0f - std::exp(-2.0f * kPi * 12.0f * seconds), toRate = 2.0f / seconds;
        s_rawRate.x += (step.x * toRate - s_rawRate.x) * share;
        s_rawRate.y += (step.y * toRate - s_rawRate.y) * share;
        s_rawRate.z += (step.z * toRate - s_rawRate.z) * share;
    }
    s_rawWas = q;
    const float rawSpeed = std::sqrt(s_rawRate.x * s_rawRate.x + s_rawRate.y * s_rawRate.y + s_rawRate.z * s_rawRate.z) * (180.0f / kPi);  // degrees a second
    const float hzNow = adaptMs > 0.0f ? turnHz * (1.0f + rawSpeed / 15.0f) : turnHz;  // as much again for every 15 degrees a second
    if (turnHz > 0.0f) {
        const float share = 1.0f - std::exp(-2.0f * kPi * hzNow * seconds);
        s_turn[0] = towards(s_turn[0], q, share);
        s_turn[1] = towards(s_turn[1], s_turn[0], share);
    }
    // The head for the aim's limit and the walk beside a pose candidate (g_facing, above): the located turn through the fixed filter's own two low-passes, whatever "poseadapt"
    // opens or "poserate" carries, and no lead. Kept up every frame, so a candidate switched on has it at once.
    static XrQuaternionf s_facing[2] = {};
    if (fresh || AngleBetween(q, s_facing[1]) > 40.0f || turnHz <= 0.0f)
        s_facing[0] = s_facing[1] = q;
    if (turnHz > 0.0f) {
        const float share = 1.0f - std::exp(-2.0f * kPi * turnHz * seconds);
        s_facing[0] = towards(s_facing[0], q, share);
        s_facing[1] = towards(s_facing[1], s_facing[0], share);
    }
    const float rateTry = camera::PoseTry(camera::kPoseRate);
    g_facing = s_facing[1];
    g_facingSplit = adaptMs > 0.0f || rateTry != 0.0f;
    g_poseBy = adaptMs > 0.0f ? headtest::kByAdapt : headtest::kByFixed;
    g_poseRate = 0.0;
    if (placeHz > 0.0f) {
        const float share = 1.0f - std::exp(-2.0f * kPi * placeHz * seconds);
        auto step = [share](XrVector3f& p, const XrVector3f& to) { p.x += (to.x - p.x) * share, p.y += (to.y - p.y) * share, p.z += (to.z - p.z) * share; };
        step(s_place[0], centre);
        step(s_place[1], s_place[0]);
    }
    if (turnHz <= 0.0f && placeHz <= 0.0f)
        return;
    auto mul = [](const XrQuaternionf& l, const XrQuaternionf& r) {
        return XrQuaternionf{l.w * r.x + l.x * r.w + l.y * r.z - l.z * r.y, l.w * r.y - l.x * r.z + l.y * r.w + l.z * r.x, l.w * r.z + l.x * r.y - l.y * r.x + l.z * r.w, l.w * r.w - l.x * r.x - l.y * r.y - l.z * r.z};
    };
    // The filter's lag and the picture's age turn the picture away from where the head is by the time it's seen, so the compositor swings it further and its edge shows: carried on by the filtered
    // turn's own speed, itself smoothed, or it brings the noise back. It needn't be exact: the compositor still takes the world to where the head is.
    XrQuaternionf f = s_turn[1];
    if (turnHz > 0.0f && seconds > 0.0f) {
        XrQuaternionf step = mul(f, XrQuaternionf{-s_turnWas.x, -s_turnWas.y, -s_turnWas.z, s_turnWas.w});
        if (step.w < 0.0f)
            step = {-step.x, -step.y, -step.z, -step.w};
        const float share = 1.0f - std::exp(-2.0f * kPi * 3.0f * seconds);
        const float toSpeed = 2.0f / seconds;
        s_speed.x += (step.x * toSpeed - s_speed.x) * share;
        s_speed.y += (step.y * toSpeed - s_speed.y) * share;
        s_speed.z += (step.z * toSpeed - s_speed.z) * share;
        s_turnWas = f;
        // "poseadapt": carried on by the located head's own speed for as long as the picture will be old when it's shown (measured; or the ms given) plus what the opened filter still holds back;
        // not at all while the head's all but still, or its noise would come back. Else the fixed lead by the filtered turn's speed.
        XrVector3f r;
        if (adaptMs > 0.0f) {
            const float held = hzNow > 0.0f ? 1.0f / (kPi * hzNow) : 0.0f;  // two one-pole low-passes' delay
            const float lead = ((adaptMs > 1.0f ? adaptMs * 1e-3f : s_age * s_period) + held) * std::clamp((rawSpeed - 10.0f) / 30.0f, 0.0f, 1.0f);
            r = {s_rawRate.x * lead, s_rawRate.y * lead, s_rawRate.z * lead};
        } else {
            const float lead = camera::PoseTry(camera::kPoseLead) * 1e-3f;
            r = {s_speed.x * lead, s_speed.y * lead, s_speed.z * lead};
        }
        const float angle = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z);
        if (angle > 1e-5f) {
            const float kept = std::min(angle, 0.6f);  // (35 degrees at the most)
            const float s = std::sin(kept / 2) / angle, c = std::cos(kept / 2);
            f = mul(XrQuaternionf{r.x * s, r.y * s, r.z * s, c}, f);
        }
    }
    // weapon.txt "poserate" (camera.h; headtest.h RatePose). The fixed filter's turn is late and its lead late again; "poseadapt" follows the located head closely and hands on
    // its unevenness three times over (the user, 2026-11-12: less black, but "too jittery ... really bad"). Here the turn is carried from frame to frame by the head's own turn
    // rate as it is given (g_headRate) and only pulled towards the located turn, twice, at "posefilter", then carried on by the same rate for the pictures' age: nothing is held
    // back however fast the head turns, and no more of the located head's unevenness comes through than two low-passes let through. A frame without a rate, or a second in which
    // the rate given turned out not to be the head's, keeps the turn the filter beside it made (f, as it stands here), and the carried turn goes on from that. 1: the rate as it
    // comes. 2: carried on by its own change for as late as it is given (as its fit against the located head's turning says). Negative: the rate taken as the head itself has
    // it, not as the room has it (for a runtime that gives it so: the fit's line tells).
    static headtest::RatePose s_rated;
    static XrTime s_ratedAt = 0, s_ratedFrom = 0;
    static ULONGLONG s_ratedLogged = 0;
    if (rateTry != 0.0f) {
        const bool own = rateTry < 0.0f, makeUp = std::fabs(rateTry) >= 2.0f;
        // Started again with the filter (the first frame, a recenter) and after a gap in the frames (the headset off and on again, a load's hitch): no turn is carried across it.
        const bool again = fresh || s_ratedAt == 0 || time - s_ratedAt > 100000000 || time < s_ratedAt;
        if (s_ratedAt == 0)
            s_ratedFrom = time;
        s_ratedAt = time;
        const double rate[3] = {g_headRate.rate.x, g_headRate.rate.y, g_headRate.rate.z};
        // (The runtime's rate is used only once a third of a second of turning has shown it to be the head's. A head replay's is the made-up head's own.)
        if (g_replay.thisFrame && g_headRate.given)
            s_rated.TakeAsShown();
        headtest::Turn carried;
        if (s_rated.Step({q.x, q.y, q.z, q.w}, g_headRate.given ? rate : nullptr, own, makeUp, static_cast<double>(time - s_ratedFrom) * 1e-9, seconds, turnHz, s_period,
                         camera::PoseTry(camera::kPoseAhead), g_drawnAge, again, {f.x, f.y, f.z, f.w}, carried))
            f = {static_cast<float>(carried.x), static_cast<float>(carried.y), static_cast<float>(carried.z), static_cast<float>(carried.w)};
        g_poseBy = s_rated.back ? headtest::kByFallback : headtest::kByRate;
        g_poseRate = s_rated.size;
        if (const ULONGLONG now = GetTickCount64(); now - s_ratedLogged >= 1000) {
            s_ratedLogged = now;
            char line[700], fit[700];
            if (s_rated.Line(line, sizeof(line), fit, sizeof(fit), own, makeUp) > 0)
                Log("%s", line);
            if (fit[0])
                Log("%s", fit);
        }
    } else if (s_ratedAt != 0) {
        s_rated = headtest::RatePose{};  // switched off: switched on again, it starts afresh
        s_ratedAt = 0;
    }
    // The eyes: the same turn and move on both, about the head's middle.
    const XrQuaternionf inverse{-q.x, -q.y, -q.z, q.w};
    const XrQuaternionf by = mul(f, inverse);
    for (int e = 0; e < 2; ++e) {
        const XrVector3f v{views[e].pose.position.x - centre.x, views[e].pose.position.y - centre.y, views[e].pose.position.z - centre.z};
        const XrVector3f t{2 * (by.y * v.z - by.z * v.y), 2 * (by.z * v.x - by.x * v.z), 2 * (by.x * v.y - by.y * v.x)};
        views[e].pose.position = {s_place[1].x + v.x + by.w * t.x + by.y * t.z - by.z * t.y, s_place[1].y + v.y + by.w * t.y + by.z * t.x - by.x * t.z, s_place[1].z + v.z + by.w * t.z + by.x * t.y - by.y * t.x};
        views[e].pose.orientation = mul(by, views[e].pose.orientation);
    }
}

// headless: the headset isn't asking for frames (taken off, asleep: the session never got past
// synchronized), or weapon.txt "forceheadless 1" says so while it asks, and the stand-in hand is on
// (weapon.txt "standin 1"): the frame's work is done as usual, so the aim, the hands and the self-test
// (tools/selftest.ps1) run overnight; nothing is handed to the headset. Its eyes are always a standing
// level head's: the eyes 1.6 m up and 6.4 cm apart, looking straight ahead along the room's -z, with the
// field of view as last seen (none seen yet: a default), then "standin"'s pitch and "headwave"'s yaw on
// top. Never the eyes as last seen: the Steam Frame woke by itself lying face-down (2026-12-09), the
// game ran 1:45 of real frames from it, and when it slept again the headless frames kept its last eyes,
// the game's view steeply down at a dark floor where the test scripts' picture checks couldn't judge it.
// A fresh launch with no real frame has always had this head (the morning's hours of headless runs).
// Players never run headless: it needs "standin", a test word the shipped weapon.txt never has.
// The headset not asking for frames, with the stand-in hand on: the frame's work goes on
// headless (BuildStereo), for testing with nobody in the headset. weapon.txt "forceheadless 1" does
// the same while it asks (awake on a desk), so a film's head looks where "standin" says.
bool WorkedHeadless(bool asked) {
    return (!asked || g_forceHeadless.load(std::memory_order_relaxed)) && g_scWidth && input::StandInOn() && config::Get().mode == config::Mode::Stereo &&
           g_stereoTest == kTestViews;
}

// ---- The tank's inside (cabinrun.h; docs\research\tank-cabin.md) ----
// The eyes BuildStereo last had, before any filter: what the cabin goes by where none can be located, the headless frames' standing head and a replay's made-up one
// (g_cabinMade). g_cabinFloor: how high above the room's middle that head stands (a headless frame's 1.6 m; one in the headset is about the middle).
XrView g_cabinViews[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
bool g_cabinMade = false;
float g_cabinFloor = 0.0f;
IDXGISwapChain* g_shownChain = nullptr;  // (RenderFrame's, while it runs)
bool g_cardsWait = false;                // the cards of this picture aren't drawn yet: they come over the cabin (OnPresent)

cabin::Pose CabinPose(const XrPosef& p, float floor = 0.0f) {
    return {{p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w}, {p.position.x, p.position.y - floor, p.position.z}};
}

// Before this frame's controllers are read: whether the sight's own picture is up, and where the head is.
void CabinBegin(const XrFrameState& frame, XrTime locatedFor) {
    const bool headless = WorkedHeadless(frame.shouldRender);
    cabinrun::Told told;
    told.no = g_load.on ? "a level loads" : g_film.on ? "a film" : g_cutscene ? "a scene of the game's" : nullptr;
    told.play = (headless || frame.shouldRender) && g_scWidth && config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestViews && views::Active() && !podrun::Shown();
    told.seconds = static_cast<double>(locatedFor) * 1e-9;
    if (cabinrun::Wants()) {
        if (g_cabinMade) {  // (the last frame's: a made-up head's step is nobody's)
            const XrPosef &l = g_cabinViews[kLeftEye].pose, &r = g_cabinViews[kRightEye].pose;
            told.at = CabinPose({l.orientation, {0.5f * (l.position.x + r.position.x), 0.5f * (l.position.y + r.position.y), 0.5f * (l.position.z + r.position.z)}}, g_cabinFloor);
            told.head = true;
        } else {
            constexpr XrSpaceLocationFlags kKnown = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT;
            XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
            told.head = XR_SUCCEEDED(xrLocateSpace(g_viewSpace, g_space, locatedFor, &head)) && (head.locationFlags & kKnown) == kKnown;
            if (told.head)
                told.at = CabinPose(head.pose);
        }
    }
    cabinrun::Begin(told, g_device);
}

// The cabin over the game's finished picture, as the eyes see it where they are now: located once more, as late as can be, so that it stands still in the room.
// drawn: the eyes that picture was drawn for, `pose` their number. eyes: what the headset is to be told instead. False: not drawn, everything as without it.
bool DrawCabin(ID3D11Texture2D* back, const XrPosef (&drawn)[2], uint32_t pose, XrPosef (&eyes)[2]) {
    XrView views[2] = {g_cabinViews[kLeftEye], g_cabinViews[kRightEye]};
    if (cabinrun::AsDrawn(pose)) {
        views[kLeftEye].pose = drawn[kLeftEye], views[kRightEye].pose = drawn[kRightEye];
    } else if (!g_cabinMade) {
        XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
        locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        locate.displayTime = g_frameShownAt;
        locate.space = g_space;
        XrViewState state{XR_TYPE_VIEW_STATE};
        XrView now[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
        uint32_t count = 0;
        if (XR_SUCCEEDED(xrLocateViews(g_session, &locate, &state, 2, &count, now)) && count == 2 && (state.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT)) {
            FitLenses(now);
            views[kLeftEye] = now[kLeftEye], views[kRightEye] = now[kRightEye];
        }
    }
    cabinrun::Shown shown;
    shown.back = back, shown.pose = pose;
    shown.turn = CabinPose(drawn[kLeftEye]).q;
    const bool sideBySide = g_sideBySide;
    g_sideBySide = true;  // (both eyes are in this picture: each has its own field, EyeFov)
    for (int e = 0; e < 2; ++e) {
        eyes[e] = views[e].pose;
        eyes[e].orientation = views[kLeftEye].pose.orientation;  // (one turn for both, as the game's own picture goes out: renderPose)
        shown.eye[e] = CabinPose(eyes[e], g_cabinFloor);
        const XrFovf field = EyeFov(e, GameFov(true));
        shown.field[e][0] = std::tan(field.angleLeft), shown.field[e][1] = std::tan(field.angleRight);
        shown.field[e][2] = std::tan(field.angleUp), shown.field[e][3] = std::tan(field.angleDown);
    }
    g_sideBySide = sideBySide;
    return cabinrun::Draw(g_device, shown);
}

// The picture of his controller that waited for it (OnPresent): over the cabin, by the eyes it was drawn for; eyes null: no cabin after all, the card's own frame gone
// through with nothing drawn.
void LateCards(const XrPosef* eyes) {
    g_cardsWait = false;
    if (!eyes) {
        cardrun::Present(g_shownChain);
        return;
    }
    const XrPosef &l = eyes[kLeftEye], &r = eyes[kRightEye];
    const XrQuaternionf& q = l.orientation;
    gripicon::Camera c;
    const float rows[9] = {1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.w * q.z),     2 * (q.x * q.z - q.w * q.y),      // the head's right in the room,
                           2 * (q.x * q.y - q.w * q.z),     1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z + q.w * q.x),      // its up,
                           2 * (q.x * q.z + q.w * q.y),     2 * (q.y * q.z - q.w * q.x),     1 - 2 * (q.x * q.x + q.y * q.y)};  // its back
    std::copy(std::begin(rows), std::end(rows), c.rows);
    c.eye[0] = 0.5f * (l.position.x + r.position.x), c.eye[1] = 0.5f * (l.position.y + r.position.y), c.eye[2] = 0.5f * (l.position.z + r.position.z);
    const XrFovf field = GameFov(true);
    c.fov = 2.0f * field.angleUp, c.aspect = std::tan(field.angleRight) / std::tan(field.angleUp);
    for (int e = 0; e < 2; ++e) {
        const XrVector3f& p = eyes[e].position;
        c.along[e] = (p.x - c.eye[0]) * rows[0] + (p.y - c.eye[1]) * rows[1] + (p.z - c.eye[2]) * rows[2];
        if (!views::OffCentre(e, c.off[e][0], c.off[e][1]))
            c.off[e][0] = c.off[e][1] = 0.0f;
    }
    const cardrun::Late late{&c, {q.x, q.y, q.z, q.w}, {c.eye[0], c.eye[1], c.eye[2]}};
    const cabinrun::Drawing own;  // (after the game's HUD is done, none of the mod's hooks may take it for a piece of that)
    cardrun::Present(g_shownChain, &late);
}

void BuildStereo(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, XrTime displayTime, FrameLayers& out,
                 bool headless = false) {
    XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};
    locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    locate.displayTime = displayTime;
    locate.space = g_space;
    XrViewState viewState{XR_TYPE_VIEW_STATE};
    XrView views[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
    uint32_t viewCount = 0;
    if (headless) {
        // (Said as each stretch of these frames begins: RenderFrame.)
        for (int e = 0; e < 2; ++e) {
            views[e].pose.orientation = {0.0f, 0.0f, 0.0f, 1.0f};
            views[e].pose.position = {e == 0 ? -0.032f : 0.032f, 1.6f, 0.0f};
            views[e].fov = g_haveLastViews ? g_lastViews[e].fov : XrFovf{-0.87f, 0.87f, 0.87f, -0.87f};
        }
        // "standin 1 45": the head tilted up that far about its own right (test shots into the sky).
        if (const float pitch = input::StandInPitch(); pitch != 0.0f) {
            const XrQuaternionf t{std::sin(pitch / 2), 0.0f, 0.0f, std::cos(pitch / 2)};
            for (XrView& v : views) {
                const XrQuaternionf q = v.pose.orientation;
                v.pose.orientation = {q.w * t.x + q.x * t.w + q.y * t.z - q.z * t.y,
                                      q.w * t.y - q.x * t.z + q.y * t.w + q.z * t.x,
                                      q.w * t.z + q.x * t.y - q.y * t.x + q.z * t.w,
                                      q.w * t.w - q.x * t.x - q.y * t.y - q.z * t.z};
            }
        }
        // "headwave 30 2": the head turning, to see which pose each picture gets.
        if (const float yaw = camera::HeadWaveYaw(); yaw != 0.0f) {
            const XrQuaternionf t{0.0f, std::sin(yaw / 2), 0.0f, std::cos(yaw / 2)};
            for (XrView& v : views) {
                const XrQuaternionf q = v.pose.orientation;
                v.pose.orientation = {t.w * q.x + t.x * q.w + t.y * q.z - t.z * q.y, t.w * q.y - t.x * q.z + t.y * q.w + t.z * q.x,
                                      t.w * q.z + t.x * q.y - t.y * q.x + t.z * q.w, t.w * q.w - t.x * q.x - t.y * q.y - t.z * q.z};
            }
        }
    } else if (!Check(xrLocateViews(g_session, &locate, &viewState, 2, &viewCount, views), "xrLocateViews") ||
               !(viewState.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT)) {
        return;
    } else {
        g_lastViews[0] = views[0], g_lastViews[1] = views[1];
        g_haveLastViews = true;
        g_viewsLocatedNow = true;  // (this frame's: what a film's screen may be placed by)
        if (!FitLenses(views)) {
            // The headset's own field of each eye, for the move "offcentre auto" (or a Pimax with no line) draws the pictures with (views.cpp; said when it changes).
            const XrFovf& l = views[0].fov;
            const XrFovf& r = views[1].fov;
            const float left[4] = {l.angleLeft, l.angleRight, l.angleUp, l.angleDown}, right[4] = {r.angleLeft, r.angleRight, r.angleUp, r.angleDown};
            float outward = 0.0f, down = 0.0f;
            if (offcentre::FromField(left, right, outward, down))
                views::SetHeadsetField(outward, down, g_needsOffCentre);
        }
    }
    // The head replay (headtest.h): with nobody in the headset, a made-up head in place of this one. Everything from the filter on is as played.
    if (g_replay.wanted)
        ReplayHead(views, displayTime, headless);
    // weapon.txt "poserate": the head's own turn rate for the time the head is located for, as the runtime has it from the headset's motion sensors (the headset itself in
    // the room's space, its angular velocity asked for with its place); under a head replay the made-up head's own. A headless frame's stood-in eyes have none.
    g_headRate.given = false;
    if (camera::PoseTry(camera::kPoseRate) != 0.0f) {
        if (g_replay.thisFrame) {
            double rate[3];
            headtest::RateAt(g_replay.config, g_replay.base, g_replay.locatedAt, g_replay.locatedFrame, rate);
            g_headRate.rate = {static_cast<float>(rate[0]), static_cast<float>(rate[1]), static_cast<float>(rate[2])};
            g_headRate.given = true;
        } else if (!headless) {
            XrSpaceVelocity velocity{XR_TYPE_SPACE_VELOCITY};
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
            location.next = &velocity;
            if (XR_SUCCEEDED(xrLocateSpace(g_viewSpace, g_space, displayTime, &location)) && (velocity.velocityFlags & XR_SPACE_VELOCITY_ANGULAR_VALID_BIT)) {
                g_headRate.rate = velocity.angularVelocity;
                g_headRate.given = true;
            }
        }
    }
    // The head as located for this frame's display time, before any filter (under a head replay, the made-up located head): what the edge's line holds the picture's
    // pose against.
    const XrQuaternionf locatedTurn = views[kLeftEye].pose.orientation;
    g_cabinViews[kLeftEye] = views[kLeftEye], g_cabinViews[kRightEye] = views[kRightEye];  // (for the tank's inside: DrawCabin)
    g_cabinMade = headless || g_replay.thisFrame, g_cabinFloor = headless ? 1.6f : 0.0f;
    FilterViews(views, displayTime);

    // Alternate eyes only work if the game builds exactly one camera between two Presents: with
    // none, this frame was built for the eye before; with two, one frame was never shown. Count.
    {
        static uint32_t builds[4] = {};
        static ULONGLONG lastLog = 0;
        ++builds[std::min(camera::TakeCameraBuilds(), 3u)];
        ULONGLONG now = GetTickCount64();
        if (now - lastLog >= 1000) {
            lastLog = now;
            Log("Frames: camera builds between two Presents: none %u, one %u, two %u, more %u", builds[0], builds[1],
                builds[2], builds[3]);
            std::fill(std::begin(builds), std::end(builds), 0u);
        }
    }

    // Doubling test (Scroll Lock): frozen, nothing new is shown, so turning the head shows
    // whether the compositor holds a still picture steady; mono, every frame goes to both eyes
    // from between them, so there is no alternating.
    if (g_stereoTest == kTestFreeze || camera::PoseTry(camera::kFreezeView) != 0.0f) {
        if (g_eyeValid[kLeftEye] && g_eyeValid[kRightEye])
            BuildProjection(out);
        return;
    }
    // This frame belongs to one eye (in the mono test, both); remember the pose it is shown for.
    // The camera is turned with the left eye's orientation for either eye, so both images are
    // handed over with that orientation and their own eye's position: if the headset's eyes look
    // in slightly different directions (angled displays), the right image would otherwise sit off.
    int lag = config::Get().poseLag;
    const XrPosef* guessed = lag > 0 && g_posesKept >= lag ? g_poseHistory[(g_poseNewest - (lag - 1) + kPoseHistory) % kPoseHistory] : nullptr;
    // The pose this picture was really drawn with, named by its own main view; not named, as old as the last one's.
    const XrPosef* drawnPoses = nullptr;
    bool drawnNamed = false;  // (for the head replay's line: named by its own main view, and which pose)
    uint32_t drawnPose = 0;
    {
        uint32_t drawnId = 0;
        if (camera::TakeDrawnPose(drawnId) && g_poseSeq - drawnId < kPoseRing) {
            const uint32_t age = g_poseSeq - drawnId + 1;
            g_poseAgeChanges += age != g_drawnAge;
            g_drawnAge = age;
            ++g_poseAges[std::min(age, 5u)];
            drawnPoses = g_poseById[drawnId % kPoseRing];
            drawnNamed = true;
            drawnPose = drawnId;
            if (guessed) {
                const float off = AngleBetween(guessed[kLeftEye].orientation, drawnPoses[kLeftEye].orientation);
                g_poseGuessOff += off;
                g_poseGuessWorst = std::max(g_poseGuessWorst, off);
            }
        } else {
            ++g_poseUnnamed;
            if (g_poseSeq > g_drawnAge && g_drawnAge <= kPoseRing) {
                drawnPose = g_poseSeq - g_drawnAge + 1;
                drawnPoses = g_poseById[drawnPose % kPoseRing];
            }
        }
        if (const ULONGLONG now = GetTickCount64(); now - g_poseLogged >= 1000) {
            g_poseLogged = now;
            const uint32_t named = g_poseAges[0] + g_poseAges[1] + g_poseAges[2] + g_poseAges[3] + g_poseAges[4] + g_poseAges[5];
            Log("Head poses: pictures drawn with the pose 1 frame old %u, 2 %u, 3 %u, 4 %u, older %u, not named %u; it changed %u times; pose_lag's guess off by %.2f degrees on average, %.2f at the worst%s",
                g_poseAges[1], g_poseAges[2], g_poseAges[3], g_poseAges[4], g_poseAges[5], g_poseUnnamed, g_poseAgeChanges, named ? g_poseGuessOff / named : 0.0, g_poseGuessWorst,
                camera::PoseByDraw() ? "" : " (the guess in use)");
            std::fill(std::begin(g_poseAges), std::end(g_poseAges), 0u);
            g_poseUnnamed = g_poseAgeChanges = 0;
            g_poseGuessOff = 0.0;
            g_poseGuessWorst = 0.0f;
        }
    }
    auto renderPose = [&](int e) {
        const XrPosef* poses = camera::PoseByDraw() && drawnPoses ? drawnPoses : guessed;
        XrPosef pose = poses ? poses[e] : views[e].pose;  // lag 0, or not enough frames yet
        pose.orientation = poses ? poses[kLeftEye].orientation : views[kLeftEye].pose.orientation;
        if (poses && poses == drawnPoses && cabinrun::Builds())
            cabinrun::Raised(drawnPose, &pose.orientation.x);  // (a picture for the tank's monitor: its camera went up and down with the gun)
        // weapon.txt "posetest 2": the layer told otherwise every other second, the picture not.
        if (const float degrees = camera::PoseTry(3); degrees != 0.0f && (GetTickCount64() / 1000) % 2 == 0) {
            const float half = degrees * kPi / 360.0f, s = std::sin(half), c = std::cos(half);
            const XrQuaternionf q = pose.orientation;
            pose.orientation = {c * q.x + s * q.z, c * q.y + s * q.w, c * q.z - s * q.x, c * q.w - s * q.y};
        }
        return pose;
    };
    {
        static ULONGLONG lastLog = 0;
        ULONGLONG now = GetTickCount64();
        if (now - lastLog >= 10000) {
            lastLog = now;
            const XrQuaternionf& l = (headless ? views : g_lastViews)[kLeftEye].pose.orientation;  // (as the headset gave them)
            const XrQuaternionf& r = (headless ? views : g_lastViews)[kRightEye].pose.orientation;
            float dot = std::fabs(l.x * r.x + l.y * r.y + l.z * r.z + l.w * r.w);
            float angle = 2.0f * std::acos(std::min(dot, 1.0f)) * 180.0f / kPi;
            const XrFovf& fl = views[kLeftEye].fov;
            const XrFovf& fr = views[kRightEye].fov;
            Log("Eyes: %.2f degrees apart in direction; left fov %.1f/%.1f/%.1f/%.1f, right %.1f/%.1f/%.1f/%.1f "
                "(left/right/up/down, degrees)",
                angle, fl.angleLeft * 180.0f / kPi, fl.angleRight * 180.0f / kPi, fl.angleUp * 180.0f / kPi,
                fl.angleDown * 180.0f / kPi, fr.angleLeft * 180.0f / kPi, fr.angleRight * 180.0f / kPi,
                fr.angleUp * 180.0f / kPi, fr.angleDown * 180.0f / kPi);
        }
    }
    const XrVector3f& a = views[kLeftEye].pose.position;
    const XrVector3f& b = views[kRightEye].pose.position;
    float ipd = std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
    // How rough the located head is, once a second: how far each frame's place and turn are from carrying on as the last two frames went (what moving the head smoothly would have no
    // more than a little of). All of the place goes into the game's cameras, and the compositor can't correct it.
    {
        static XrVector3f s_place[2] = {};
        static XrQuaternionf s_turn[2] = {};
        static int s_have = 0;
        static double s_placeSum = 0.0, s_turnSum = 0.0, s_speedSum = 0.0;
        static float s_placeWorst = 0.0f, s_turnWorst = 0.0f;
        static uint32_t s_count = 0;
        static ULONGLONG s_logged = 0;
        static bool s_headless = false;  // (the last frame's eyes were the headless frames' standing head)
        // The headless frames' standing head and the located one are two heads: the step from the one to the other, as the frames switch, is neither's
        // moving. Not counted: a headset lying still that sleeps or wakes (or "forceheadless" switched while it's awake) would read for that second as a
        // head moving like a person's, which tools/selftest.ps1 and the films' guard refuse to run beside.
        if (headless != s_headless)
            s_have = 0;
        s_headless = headless;
        const XrVector3f place{(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
        const XrQuaternionf turn = views[kLeftEye].pose.orientation;
        if (s_have >= 2) {
            const float dx = place.x - 2 * s_place[0].x + s_place[1].x, dy = place.y - 2 * s_place[0].y + s_place[1].y, dz = place.z - 2 * s_place[0].z + s_place[1].z;
            const float placeRough = std::sqrt(dx * dx + dy * dy + dz * dz) * 1000.0f;
            const float step = AngleBetween(turn, s_turn[0]), lastStep = AngleBetween(s_turn[0], s_turn[1]);
            const float turnRough = std::fabs(step - lastStep);
            s_placeSum += placeRough, s_turnSum += turnRough, s_speedSum += step;
            s_placeWorst = std::max(s_placeWorst, placeRough);
            s_turnWorst = std::max(s_turnWorst, turnRough);
            ++s_count;
        }
        s_place[1] = s_place[0], s_place[0] = place;
        s_turn[1] = s_turn[0], s_turn[0] = turn;
        s_have = std::min(s_have + 1, 2);
        if (const ULONGLONG now = GetTickCount64(); now - s_logged >= 1000 && s_count) {
            s_logged = now;
            // (A head replay's seconds are marked: the scripts that tell a worn headset by this line must not take the made-up head for a person's.)
            Log("Head rough%s: turning %.0f degrees a second; a frame's turn off the last's by %.3f degrees on average, %.2f at the worst; its place off a straight line by %.2f mm on average, %.2f at the worst",
                now - g_replay.lastAt < 1500 ? " (a replay's made-up head)" : "", s_speedSum / s_count * 72.0, s_turnSum / s_count, s_turnWorst, s_placeSum / s_count, s_placeWorst);
            s_placeSum = s_turnSum = s_speedSum = 0.0;
            s_placeWorst = s_turnWorst = 0.0f;
            s_count = 0;
        }
    }
    {
        XrPosef head = views[kLeftEye].pose;
        head.position = {(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
        // weapon.txt "standin 1": a right hand while the controller sleeps. Beside a pose candidate it aims where the head faces as the aim's limit takes it (g_facing), not
        // along the picture's own pose: the user's aim stood at that limit through the head shakes of 2026-11-12, so this is the look yaw a candidate hands the game.
        XrPosef standInHead = head;
        if (g_facingSplit)
            standInHead.orientation = g_facing;
        input::StandIn(standInHead);
        // The hands' places are measured from the head and drawn into the next picture, from the pose that picture's views were built with: measured from
        // the newest, the gun and arms were off by the head's turn in the frames between, and by more or less from frame to frame as the build fell either side of this.
        uint32_t handsPose = 0;
        if (uint32_t nextId = 0; camera::PoseByDraw() && camera::NextDrawnPose(nextId) && g_poseSeq - nextId < kPoseRing) {
            const XrPosef* p = g_poseById[nextId % kPoseRing];
            head.orientation = p[kLeftEye].orientation;
            head.position = {(p[kLeftEye].position.x + p[kRightEye].position.x) / 2, (p[kLeftEye].position.y + p[kRightEye].position.y) / 2,
                             (p[kLeftEye].position.z + p[kRightEye].position.z) / 2};
            handsPose = nextId;
        }
        camera::SetHandsPose(handsPose);
        hands::Update(head);
        input::NoteHead(head);  // (the next Sync's spot and quick knife, #41)
        wristdraw::NoteHead(head);  // (the wrist counter, #22: the head the hands are placed from)
        if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether)
            PublishPose(head);
        gearsounds::Frame();
        if (togetherpolicy::Current() == togetherpolicy::Mode::kCampaign) {  // (the campaign's own lessons: its missions, its controls)
            tutorialrun::Step(head);
            cardplay::Frame();  // (the pictures of his controller, each in its moment: cardplay.h)
            cardrun::Step(head);
        }
        leverrun::Frame();
    }
    // weapon.txt "watch": where the head and hands are, for lining the game's arms up with them.
    if (skin::Watching()) {
        static ULONGLONG lastPoses = 0;
        ULONGLONG now = GetTickCount64();
        if (now - lastPoses >= 1000) {
            lastPoses = now;
            const XrQuaternionf& h = views[kLeftEye].pose.orientation;
            char hands[2][128] = {"untracked", "untracked"};
            for (int i = 0; i < 2; ++i) {
                XrPosef p;
                if (input::HandPose(i, p))
                    snprintf(hands[i], sizeof(hands[i]), "(%.3f %.3f %.3f) q (%.3f %.3f %.3f %.3f)", p.position.x,
                             p.position.y, p.position.z, p.orientation.x, p.orientation.y, p.orientation.z,
                             p.orientation.w);
            }
            Log("Poses: head (%.3f %.3f %.3f) q (%.3f %.3f %.3f %.3f); left hand %s; right hand %s",
                (a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2, h.x, h.y, h.z, h.w, hands[0], hands[1]);
        }
    }
    int eye = g_nextEye;
    // The jet's targeting pod on its screen (podrun.h), or the few frames into it and out of it: no eyes made of this picture; everything else as ever.
    const bool pod = podrun::Shown();
    bool perEye = g_stereoTest == kTestViews && views::Active() && !pod;
    bool mono = g_stereoTest == kTestMono;
    // Until BF3 draws the two views (the first frames, or no hook), depth 3D.
    bool fromDepth = g_stereoTest == kTestDepth || (g_stereoTest == kTestViews && !perEye && !pod);
    bool hybrid = g_stereoTest == kTestHybrid;
    const bool held[3] = {g_sideBySide, g_loadPicture, g_fillActive};
    g_sideBySide = false;
    g_loadPicture = false;
    g_fillActive = false;
    if (pod) {  // (the eyes' last picture as it was, should it be held; no scene in the pod's own camera)
        g_sideBySide = held[0], g_loadPicture = held[1], g_fillActive = held[2];
        g_cutscene = g_sceneRaw = false;
        aim::NoteScene(false);
    }
    // Three pictures in a row, so a picture that missed its turn in ordinary play doesn't flick. Counted with
    // the headset asleep too (headless): a load's first pictures set it, and only the headset's branch below
    // cleared it, so it stayed on and kept the aim, mouse aim and the free hands off (the self-test, 20:34).
    bool unturned = false;
    if (perEye) {
        static int s_unturnedRun = 0, s_scriptedRun = 0, s_cutsceneRun = 0;
        int scripted = 0;
        const bool none = g_viewTurnOn && camera::TakeTurned(&scripted) == 0;
        if (fullcamrun::On())
            scripted = 0;  // (the pod's or the drone's own camera, whatever its kind: no scene)
        s_unturnedRun = none ? s_unturnedRun + 1 : 0;
        sceneendsrun::g_unturned.store(none, std::memory_order_relaxed);  // (for skin::NoteScriptedRun, below)
        unturned = s_unturnedRun >= 3;
        if (unturned != g_unturnedLogged) {
            g_unturnedLogged = unturned;
            Log("Views: %s", unturned ? "the game draws without the head's turn (a cutscene's camera): the picture "
                                        "is kept still in the room, the head looks about it"
                                      : "the head's turn is in the game's camera again");
        }
        // Counted as one run with the unturned ones: a cutscene going from one to the other (a load's empty views,
        // then the drive) never leaves the look angles to be written or looked for in between.
        s_scriptedRun = scripted > 0 ? s_scriptedRun + 1 : 0;
        skin::NoteScriptedRun(s_scriptedRun);  // (weapon.txt "scenestart 1" alone: the next picture's arms the scene's own or the player's, scenestart.h)
        s_cutsceneRun = none || scripted > 0 ? s_cutsceneRun + 1 : 0;
        const bool cutsceneWas = g_cutscene;
        g_cutscene = s_cutsceneRun >= 3;
        g_sceneRaw = s_cutsceneRun > 0;
        aim::NoteScene(g_sceneRaw);  // (the look kept through a scene is written again only after calm pictures: aim.cpp's ResumeFrame)
        // weapon.txt "sceneburst N" (a test): N pictures of both eyes from this picture on, the frame a scene's end is known (the burst's first copy is this
        // Present's picture, below), so the hand-over is seen frame by frame (tools\scenesnapcheck.ps1). Readied as the scene begins (its textures made
        // then, in the scene, never a stall at the hand-over), taken at its end; one not readied (the word written mid-scene) made and taken at the end.
        {
            static bool s_burstReady = false;
            const int frames = skin::SceneBurst();
            if (!cutsceneWas && g_cutscene && frames > 0) {
                depth3d::BurstArm(frames);
                s_burstReady = true;
            } else if (cutsceneWas && !g_cutscene && frames > 0) {
                if (s_burstReady)
                    depth3d::BurstStart();
                else
                    effects::BurstNow(frames, 1, 0);
                Log("Views: a scene's end: %d pictures of both eyes from this one (weapon.txt sceneburst; the hands' gate %s)", frames,
                    skin::SceneSnap() ? "opens now (scenesnap 1)" : "as before (scenesnap 0)");
            }
            if (cutsceneWas && !g_cutscene)
                s_burstReady = false;
        }
        // A second of play after a scene: the next scripted camera begins a new one (sceneview.h), its straight ahead where the head faces then.
        g_sceneNumber = sceneview::StepScenes(g_scenes, GetTickCount64(), g_cutscene);
        if ((s_scriptedRun >= 3) != g_scriptedLogged) {
            g_scriptedLogged = s_scriptedRun >= 3;
            Log("Views: %s", g_scriptedLogged ? "the game draws from a scripted camera (a cutscene's or a ride's): "
                                                "it's turned to the head about its own yaw, the horizon level, and "
                                                "the rest is as in a cutscene (the look angles left alone, no free "
                                                "hands)"
                                              : "the game draws from its scripted camera no more");
        }
    }
    if (static float s_fillShot = 0.0f; camera::PoseTry(camera::kFillShot) != s_fillShot) {
        s_fillShot = camera::PoseTry(camera::kFillShot);
        if (headless || perEye)
            FilmFill(back, desc, views);
    }
    // He has pulled himself back from the tank's sight: its inside over this picture, the picture itself on its monitor (cabinrun.h), and the headset told the eyes it
    // was drawn for, not the picture's. Without that nothing of it is here.
    XrPosef cabinEyes[2];
    const bool cabin = cabinrun::Out() && perEye && !unturned && !g_cutscene && !g_load.on && DrawCabin(back, {renderPose(kLeftEye), renderPose(kRightEye)}, drawnPose, cabinEyes);
    if (g_cardsWait)
        LateCards(cabin ? cabinEyes : nullptr);
    if (cabin)
        vrmenu::Eyes(cabinEyes[kLeftEye], cabinEyes[kRightEye]);
    else if (!pod)
        vrmenu::Eyes(renderPose(kLeftEye), renderPose(kRightEye));
    if (headless || pod) {
        if (!pod)
            vrmenu::IntoEyes(g_device, back, EyeFov(kLeftEye, GameFov(true)), EyeFov(kRightEye, GameFov(true)), true);  // (a film's: what the headset would be given)
        depth3d::SaveIfAsked(g_device, back, L"eye_both.bmp");
    } else if (perEye) {
        // Both eyes are in this picture, side by side: the left eye's swapchain takes it whole and
        // each eye shows its half; or, with the picture's edge carried outwards round it, a bigger one.
        // (A loading screen, weapon.txt "loadeye 1": no eyes in it, its middle half for both, as it is.)
        // (Nor with the pictures off-centre: the edge carried outward is laid out round a centred picture's field.)
        const bool loading = g_load.on;
        const bool offCentre = views::OffCentreMost() > 0.0f;
        if (static bool s_said = false; offCentre && camera::PoseTry(camera::kEdgeFill) != 0.0f && !s_said) {
            s_said = true;
            Log("Edge fill: left off while each eye's picture is drawn off-centre (its layout is a centred picture's)");
        }
        // (Nor over the tank's inside, whose picture ends where the lens does; nor is an eye's half held back there: it goes with this frame's own eyes.)
        const bool fill = !cabin && !loading && !offCentre && camera::PoseTry(camera::kEdgeFill) != 0.0f && desc.SampleDesc.Count == 1 && PrepareFill(desc, views);
        const bool leftHeld = !cabin && !loading && HoldLeftEye(back, desc);
        if (cabin)
            g_heldHalfThere = false;
        if (loading) {
            g_heldHalfThere = false;  // ("halfeye": no half from before the load is put back after it)
            if (!g_loadPlaced) {
                const XrQuaternionf& q = views[kLeftEye].pose.orientation;
                const float turn[4] = {q.x, q.y, q.z, q.w};
                g_loadYaw = filmwatch::Yaw(turn);
                g_loadPlaced = true;
            }
        }
        const XrFovf shared = GameFov(true);  // (one eye's half)
        const XrFovf fields[2] = {EyeFov(kLeftEye, shared), EyeFov(kRightEye, shared)};
        if (fill ? !SubmitFilled(back, desc) : !SubmitImage(back, desc, g_swapchains[kLeftEye], &fields))
            return;
        g_fillActive = fill;
        for (int e = 0; e < 2; ++e) {
            if (e == kLeftEye && leftHeld && g_eyeValid[e])
                continue;  // its picture is the frame before's, and so is its pose
            g_eyePose[e] = cabin ? cabinEyes[e] : renderPose(e);
            if (unturned || loading) {
                const float still = loading ? g_loadYaw : g_viewTurnYaw;
                g_eyePose[e].orientation = {0.0f, std::sin(still / 2), 0.0f, std::cos(still / 2)};
            }
            g_eyeValid[e] = true;
        }
        g_sideBySide = true;
        g_loadPicture = loading;
        if (!loading)
            vrmenu::IntoEyes(g_device, back, EyeFov(kLeftEye, GameFov(true)), EyeFov(kRightEye, GameFov(true)), false);
        depth3d::SaveIfAsked(g_device, back, L"eye_both.bmp");  // depth3d.txt "save N"
    } else if (fromDepth || hybrid) {
        // Hybrid: this frame was rendered from `eye`, which gets it unchanged; the other eye is a
        // full eye distance away.
        if (!SubmitDepth3D(back, desc, ipd, hybrid ? (eye == kLeftEye ? -1.0f : 1.0f) : 2.0f))
            return;
        for (int e = 0; e < 2; ++e) {
            g_eyePose[e] = renderPose(e);
            g_eyeValid[e] = true;
        }
    } else {
        for (int e = 0; e < 2; ++e) {
            if (e != eye && !mono)
                continue;
            if (!SubmitImage(back, desc, g_swapchains[e]))
                return;
            g_eyePose[e] = renderPose(e);
            g_eyeValid[e] = true;
        }
        UpdateMirror(back, desc, mono ? kLeftEye : eye);
    }
    // The pose this picture goes out with as it's handed over (headless under a head replay: as it would be), for the two meters that run with somebody in the headset
    // too and for the head replay's line with the camera it was drawn from.
    // (Not with the tank's inside over it: what goes out then is the cabin as the eyes see it now, and neither meter has anything to hold that against.)
    if (const bool handed = !headless && perEye; !cabin && (handed || g_replay.thisFrame)) {
        XrPosef shown[2] = {renderPose(kLeftEye), renderPose(kRightEye)};
        if (handed) {
            shown[kLeftEye] = g_eyePose[kLeftEye], shown[kRightEye] = g_eyePose[kRightEye];
        } else if (unturned) {
            for (XrPosef& pose : shown)
                pose.orientation = {0.0f, std::sin(g_viewTurnYaw / 2), 0.0f, std::cos(g_viewTurnYaw / 2)};
        }
        const bool byDraw = camera::PoseByDraw() && drawnPoses;
        // (The right eye's turn: both eyes go out with one turn, but with the left eye at half rate, weapon.txt "halfeye", the left one's is the picture before's on the
        // frames between.)
        const XrQuaternionf& goes = shown[kRightEye].orientation;
        const headtest::Turn picture{goes.x, goes.y, goes.z, goes.w};
        const headtest::Turn located{locatedTurn.x, locatedTurn.y, locatedTurn.z, locatedTurn.w};
        WorldTurn world;
        // (A picture the game drew without the head's turn goes out as seen from where it was drawn, level: neither meter has anything to say of it.)
        if (!unturned) {
            // The world's turn: the camera rows the picture's own main-view uploads carried, each against the camera this pose stands for with the body the view
            // build of those rows had (that build's rows, its own head taken off, this pose put on). Told the pose it was drawn with, nothing; told another
            // build's, the head's turn between the two poses, which is how far the headset then moves the whole world. Nothing of it goes by the picture's name,
            // and the body's own turn between two builds (the stick, a scripted camera) is not in it: taken with the body of the build the pose told belongs to,
            // a stick turning 120 degrees a second read as 2.5 or 5.8 degrees where the head's step was 4.2.
            camera::DrawnWorld drawn;
            const bool have = camera::DrawnWorldView(drawn);
            if (have) {
                auto apart = [&picture](const float* rows, const camera::DrawnWorld::Build& b) {
                    return b.have ? headtest::CameraApart(rows, headtest::CameraOfPose(b.rows, {b.head[0], b.head[1], b.head[2], b.head[3]}, picture)) : -1.0;
                };
                world.last = apart(drawn.rows, drawn.build);
                if (drawn.haveFirst)
                    world.first = apart(drawn.firstRows, drawn.firstBuild);
                world.most = drawn.haveMost ? apart(drawn.mostRows, drawn.mostBuild) : world.last;
                world.mixed = drawn.mixed;
            }
            if (have && world.most >= 0.0)
                g_worldSecond.Add(world.most, world.last, drawn.marked, world.first, drawn.mixed, drawn.handsOff);
            else
                g_worldSecond.AddNone();
            // The edge: this picture's pose against the head as located for this frame's display time, in the frames in which that head turns.
            static XrQuaternionf s_locatedWas{0.0f, 0.0f, 0.0f, 1.0f};
            static XrTime s_locatedAt = 0;
            double speed = 0.0;
            if (s_locatedAt != 0 && displayTime > s_locatedAt && displayTime - s_locatedAt < 100000000)
                speed = headtest::Between({s_locatedWas.x, s_locatedWas.y, s_locatedWas.z, s_locatedWas.w}, located) / (static_cast<double>(displayTime - s_locatedAt) * 1e-9);
            s_locatedWas = locatedTurn;
            s_locatedAt = displayTime;
            g_edgeSecond.Add(headtest::Slide(picture, located), headtest::Between(picture, located), speed);
        }
        if (const ULONGLONG now = GetTickCount64(); now - g_metersLogged >= 1000) {
            g_metersLogged = now;
            char line[800];
            if (g_worldSecond.Line(line, sizeof(line)) > 0)
                Log("%s", line);
            g_worldSecond.Clear();
            if (g_edgeSecond.Line(line, sizeof(line)) > 0)
                Log("%s", line);
            g_edgeSecond.Clear();
        }
        if (g_replay.thisFrame)
            NoteReplayFrame(views, shown, byDraw ? g_drawnAge : guessed ? static_cast<uint32_t>(lag) : 0u,
                            byDraw ? (drawnNamed ? headtest::kNamed : headtest::kGuessed) : guessed ? headtest::kLag : headtest::kNewest, drawnNamed, drawnPose, world);
    }
    g_nextEye = 1 - eye;

    // Alternating: the game's next frame is for the other eye, so its camera is shifted half the
    // eye distance that way. Mono and depth 3D render from between the eyes. Hybrid moves the
    // camera by the share of the eye distance depth 3D uses, so the made eye and the rendered
    // one stay that far apart whichever is rendered.
    float side = (g_nextEye == kLeftEye ? -1.0f : 1.0f) * (g_swapEyes ? -1.0f : 1.0f);
    camera::SetEyeOffset(perEye || mono || fromDepth || pod ? 0.0f
                                                     : 0.5f * ipd * side * (hybrid ? depth3d::Strength() : 1.0f));
    // Per-eye views: each view half the eye distance out from the middle of the head.
    const float leftSide = g_swapEyes ? 1.0f : -1.0f;
    views::SetEyeOffsets(0.5f * ipd * leftSide, -0.5f * ipd * leftSide);

    // The look angles (what BF3 aims and fires along) follow the right controller when it's
    // tracked, otherwise the head. With the controller aiming, the render cameras are turned
    // so the picture still shows where the head looks.
    if (config::Get().headTracking) {
        const XrQuaternionf& head = views[kLeftEye].pose.orientation;
        // Where the head faces, for the aim's limit and the walk's direction: the picture's own pose as ever, or beside a pose candidate the smooth head without any lead
        // (g_facing), so the game's look yaw and the bullets' line never take a candidate's steps. (The head aiming by itself, with no hand, still goes by the picture's pose:
        // the game's camera then is the picture, and the layer is told that pose.)
        const XrQuaternionf& facing = g_facingSplit ? g_facing : head;
        XrPosef hand;
        // Free hands (hands.cpp): the game aims along the rifle as drawn in whichever hand holds it (the left, or by its handguard
        // alone), gliding into a hand, or easing to the head while nobody holds it. It's aimed "with the hand" all the while, so a drop
        // or a pickup never switches the source (no aim::Reset, the picture's body kept: no jump). False (dormant, or the right on the
        // pistol grip): the right controller, as before.
        XrQuaternionf freeAim{0.0f, 0.0f, 0.0f, 1.0f};
        const bool fromHands = config::Get().controllerAim && hands::Aim(freeAim);
        // The knife in the left hand (drawn or taken there at the rib cage, weapon.txt "knifehip"; free hands sleep with the knife up): the left controller,
        // so the knife's own attack goes where the hand that has it points (the review of 1863003); the right controller otherwise, as before.
        const bool knifeLeft = !fromHands && config::Get().controllerAim && input::KnifeAimPose(hand);
        const bool handAim = knifeLeft || (config::Get().controllerAim && input::AimPose(hand));
        bool useHand = fromHands || handAim;
        // The session's focus for the aim (before a source switch's reset below): the VR runtime's own menu opening or closing is a hand-over, and with it
        // up no jump of the game's look yaw is a scripted moment (aimrules.h JudgeJump: the owner's 13 menus of 2026-12-02 each read as one).
        aim::NoteFocus(g_sessionState == XR_SESSION_STATE_FOCUSED);
        static bool s_knifeLeftWas = false;
        if (useHand != g_aimingWithHand || knifeLeft != s_knifeLeftWas) {
            aim::Reset();  // switching source: don't jump by the difference between them
            g_aimingWithHand = useHand;
            s_knifeLeftWas = knifeLeft;
            Log("Aiming with %s", useHand ? (fromHands ? "the rifle in the hands (free hands)"
                                             : knifeLeft ? "the left controller (the knife in the left hand)"
                                                         : "the right controller")
                                          : "the head");
        }
        float yaw = 0.0f, pitch = 0.0f;
        // With both hands on the gun it points towards the left hand as far as the hands agree
        // (hands.cpp, steer.h).
        XrQuaternionf twoHanded;
        LookAngles(fromHands ? freeAim : useHand ? (hands::AimOrientation(twoHanded) ? twoHanded : hand.orientation) : head, yaw, pitch);
        // The knife's real swing struck something (knifestrike.h, weapon.txt "knifestrike"): the game aims from the head at the point the blade met until
        // its attack's hit lands (0.45 s), so the knife's own hit goes there whatever the controller points at; within the aim's limit below as ever.
        XrQuaternionf strikeAim;
        if (!fromHands && useHand && hands::KnifeStrikeAim(strikeAim))
            LookAngles(strikeAim, yaw, pitch);
        float aimRightDeg = 0.0f, aimUpDeg = 0.0f;  // (the hand's aim off the facing before the limit, and whether it cut in: aim::NoteSource below)
        bool aimClamped = false;
        if (useHand) {
            // BF3 only draws what's in front of where it aims. With the hand far off to one side,
            // what the head looks at isn't drawn at all, so the aim is kept within a limit of the
            // view, like a shoulder that can't swing a rifle behind the player.
            float headYaw = 0.0f, headPitch = 0.0f;
            LookAngles(facing, headYaw, headPitch);
            float limit = config::AimLimitDeg() * kPi / 180.0f;
            float offset = yaw - headYaw;
            if (offset > kPi)
                offset -= 2 * kPi;
            if (offset < -kPi)
                offset += 2 * kPi;
            const float pitchOffset = pitch - headPitch;
            aimRightDeg = -offset * 180.0f / kPi;  // (LookAngles' yaw grows turning left)
            aimUpDeg = pitchOffset * 180.0f / kPi;
            aimClamped = std::fabs(offset) > limit || std::fabs(pitchOffset) > limit;
            yaw = headYaw + std::clamp(offset, -limit, limit);
            pitch = headPitch + std::clamp(pitch - headPitch, -limit, limit);
            yaw += aim::TestTurn();  // weapon.txt "aimtest": a gun turn without moving it
        }
        // While the game draws without the head's turn (a cutscene, the jump onto the train in The
        // Great Destroyer) it doesn't use the look angles either: nothing is written then. The game
        // crashed four times at that jump (2026-10-31), the last 5 s after the picture went unturned
        // with the angles still written 144 times a second; afterwards they're taken up from where
        // the game left them, without a jump. Paused alone that wasn't enough: it crashed 2 s after the
        // picture was turned again, the angles written where they had been found before the jump.
        // They're forgotten and looked for again (aim::Forget). A scripted camera's picture, turned to the head
        // now (camera.cpp), is the game's camera all the same: g_cutscene, not "unturned", decides.
        // The picture's body (below), the latest picture's, read first: the aim starts its look yaw from it.
        static float s_body = 0.0f, s_heldYaw = 0.0f;
        static bool s_haveBody = false;
        static int s_viewMode = -1;  // the last frame's ViewMode
        // Started again (a recenter, a mode switch: ResetEyes) or without the view turn (the head aiming): a body
        // from before is stale, so the next look starts from the game's camera, as before.
        const bool bodyStale = g_bodyStale;  // (a recenter: the ride's straight ahead taken again)
        if (g_bodyStale || !useHand) {
            s_haveBody = false;
            s_viewMode = -1;
            g_bodyStale = false;
        }
        float shownCamera = 0.0f, shownTaken = 0.0f;
        const bool shown = camera::ShownTurn(shownCamera, shownTaken);
        if (s_viewMode == kViewFollow && shown) {
            if (aimback::On() && aimback::g_sceneHeld.load(std::memory_order_relaxed))
                s_heldYaw = shownTaken;  // (a scene's end held in the picture: aimback.h's SceneEnd)
            s_body = std::remainder(shownCamera + s_heldYaw, 2 * kPi);
            s_haveBody = true;
        }
        const float stick = input::TakeTurn();
        // In a gun's seat (mountseat.h; only with weapon.txt "mountgun 1") the look aims nothing (the game locks it to the seat): nothing written, no search,
        // no mouse aim, as in a cutscene; the stick's turn is the body's (never the mouse's: below, UpdateTurn). On the gun the seat's own view: the body
        // fixed to the vehicle, the eye at the gunner's place (mountseat::SeatView, which steers the gun by the hands too).
        const bool seated = mountseat::Quiet(mountgun::kLookWrites);
        g_bodyStale |= tankrun::Driving() && !g_cutscene;  // (out of the tank the look starts from the game's camera, never from the body before it)
        // What the look is taken from this frame, how far the hand's aim lies off the facing before the limit and whether the limit cut in, and whether
        // the look is meant to be written: the Javelin's lock by the tube reads it (skin.cpp's JavelinFrame: the game locks along the look). (Which of the
        // hand's aims the look took: hands' two answers above asked again, the same this frame: they only read what hands::Update left.)
        XrQuaternionf asked;
        const bool struck = !fromHands && useHand && hands::KnifeStrikeAim(asked);
        const bool steered = !fromHands && useHand && hands::AimOrientation(asked);
        aim::NoteSource(!useHand    ? aim::Source::kHead
                        : struck    ? aim::Source::kKnifeStrike
                        : fromHands ? aim::Source::kHands
                        : knifeLeft ? aim::Source::kKnifeLeft
                        : steered   ? aim::Source::kTwoHands
                                    : aim::Source::kRightController,
                        aimRightDeg, aimUpDeg, config::AimLimitDeg(), aimClamped, !(g_cutscene || seated));
        mountseat::View seatView;
        // In a vehicle's cockpit (cockpit.h) the look aims nothing either: the vehicle's camera is the seat, the head put on it, no mouse sent.
        static bool s_rode = false;
        const bool rides = useHand && !g_cutscene && cockpit::Rides(mountseat::Cockpit());
        cockpit::Ride ride;
        {
            constexpr XrViewStateFlags kHeadKnown = XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_POSITION_TRACKED_BIT;
            const float place[3] = {(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
            float faceYaw = 0.0f, facePitch = 0.0f;
            LookAngles(facing, faceYaw, facePitch);
            ride = mountseat::StepRide(rides, bodyStale, faceYaw, place, g_replay.thisFrame || (viewState.viewStateFlags & kHeadKnown) == kHeadKnown);
        }
        if (s_rode && !rides)
            headmove::NoteRecentered();  // (out of it: the soldier stands under the head where he got out)
        s_rode = rides;
        // Going Hunting's jet (mountseat::Jet; weapon.txt "jetseat 0": an ordinary seat as before): quiet like a gun's seat (no look written, no search, no
        // mouse aim, no stick turn); in the back seat the game's look gimbal turned by the mouse to where the head looks (mountseat::JetLook), the picture
        // the jet's frame turned by the head (views.cpp).
        const jetseat::Kind jet = mountseat::Jet();
        const bool passenger = rides && mountseat::Cockpit() == cockpit::Kind::kPassenger;  // (his own gun: the look written below, in the vehicle's axes)
        if (passenger) {
            g_turnDirect = false;
        } else if (g_cutscene || seated || rides) {
            aim::Forget(rides                           ? "a vehicle's cockpit: the picture rides with it"
                        : !seated                       ? nullptr
                        : jet != jetseat::Kind::kNone   ? "the jet's seat: the game's look is its seat's gimbal, steered by the head or the stick"
                        : tankrun::Driving()            ? "the tank's seat: its turret is the right stick's"
                                                         : "the gunner's seat: the game locks the look to it");
            g_turnDirect = false;
            if (seated) {
                mountseat::NoteStickTurn(stick);
                constexpr XrViewStateFlags kHeadKnown = XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_POSITION_TRACKED_BIT;
                const float headPlace[3] = {(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
                const float headTurn[4] = {head.x, head.y, head.z, head.w};
                roofrun::NoteHead(headTurn, headless || g_replay.thisFrame);  // (a recenter turns the room by where it looked: turrethold.h)
                seatView = mountseat::SeatView(headPlace, headless || g_replay.thisFrame || (viewState.viewStateFlags & kHeadKnown) == kHeadKnown, g_cutscene);
            }
        } else {
            g_turnDirect = aim::Update(yaw, ladder::LookPitch(pitch), stick, s_haveBody ? &s_body : nullptr);
        }
        {
            const float headNow[4] = {head.x, head.y, head.z, head.w};
            mountseat::JetLook(headNow, g_cutscene);
        }
        // The bare arms of The Great Destroyer follow the controllers only once the game has left the
        // view to the player for 3 s: no cutscene picture, no scripted turn
        // (the user: free hands, but not in the interrogation and its QTEs).
        {
            // Without waiting for the aim: the free arms came 5-10 s after a load, the game's own arms shown
            // meanwhile (the user, 16:08), and on the moving train its search failed for minutes (15:55).
            // Cutscenes and scripted turns still switch them off, which keeps them out of the QTEs.
            // Half a second after a cutscene's picture or a load (the game's own hands showed 3 s longer:
            // "it's not right away", 16:25); 3 s after a scripted turn, which the QTE fight is made of.
            // (aimrules.h CalmStep, as it was here: tools/emptyhandstest.cpp runs it through the owner's menus of 2026-12-02. Empty hands go by it too.)
            // weapon.txt "scenesnap" (on by default since 2026-12-03, the owner: "I want my arms back immediately"): open the frame the scene or the
            // scripted turn is over, a fist fight's turns kept 3 s as before (tools/scenesnaptest.cpp runs it through the owner's play of 2026-12-03).
            static aimrules::CalmGate s_calm;
            skin::SetBareHandsAllowed(aimrules::CalmStep(s_calm, g_cutscene, aim::Scripted(), GetTickCount64(), skin::SceneSnap(), input::QteFightHolds(), g_sceneRaw ? 1 : 0));
            // (Play's first picture after a scene: the bare arms in the next one, not the one after it. sceneends.h FirstOfPlay.)
            if (skin::BareArmsLately() && g_viewTurnOn && skin::SceneSnap() && sceneendsrun::FirstOfPlay(g_sceneRaw, aim::Scripted() || input::QteFightHolds() || input::QteKeyAwaited()))
                skin::SetBareHandsAllowed(true);
        }
        // The picture takes the hand's turn back out of the game's camera, which follows the hand
        // only while the look angles are written. Until they are (a new level, a checkpoint), the
        // hand's turn as it last was is taken out, so moving the gun doesn't move the view (it did,
        // user 2026-10-30) and the head still turns it.
        static float s_handYaw = 0.0f;
        if (g_turnDirect || !useHand)
            s_handYaw = yaw;
        const float viewYaw = seatView.on ? 0.0f : s_handYaw;  // (on a gun no hand's turn: the picture is the body's and the head's)
        // While mouse aim holds its corrections for the search's nudge of a candidate (aim::Nudging), the game's
        // facing keeps the stick's turn but not the hand's: it stays where the hand was as the nudge began. The
        // walk is taken from there, as it was while mouse aim paused outright; the picture takes out the hand's
        // turn as it is (viewYaw, LookYaw).
        static float s_facingYaw = 0.0f;
        if (!aim::Nudging())
            s_facingYaw = viewYaw;
        // One body yaw for the picture, the game yaw the room's straight ahead shows (camera.cpp: shown = body -
        // head), kept from frame to frame. With the look yaw written (or steered by the mouse) it is the look yaw
        // plus the hand's, whatever the game's camera did, and aim.cpp starts the look yaw from it wherever it
        // starts again. Without (a scripted moment, a cutscene, mouse aim waiting) the picture follows the game's
        // camera from the yaw the last picture took out of it, so the hand-over doesn't move it: each one did by
        // the gap between the camera and the yaw aimed for (up to 82 degrees in The Great Destroyer, 18:31:16) or
        // by the hand's turn while frozen. At a scripted moment from the hand's, as before: the game's turn shows.
        float lookYaw = 0.0f, lookSign = -1.0f;
        bool look = useHand && g_turnDirect && aim::LookYaw(lookYaw, lookSign);
        // (A frame of play that wrote no look: the picture's body held, never the game camera's own yaw: aimback.h's LookHold.)
        static aimback::LookHold s_lookHold;
        if (aimback::On() && s_lookHold.Step(useHand && !g_cutscene && mountseat::State() == mountgun::State::kOnFoot && !aim::Scripted(), look, s_viewMode == kViewLook, s_haveBody,
                                             god::PlayerClientSoldier(), GetTickCount64())) {
            look = true;
            lookSign = config::GetAim().invertYaw ? 1.0f : -1.0f;
            lookYaw = s_body + lookSign * stick - viewYaw;
        }
        if (seatView.on) {
            // On a mounted gun: the picture from the body's yaw, fixed to the vehicle, whatever the game's camera does as the gun turns (PureRows).
            look = true;
            lookYaw = seatView.bodyYaw;
            lookSign = -1.0f;
        }
        if (look) {
            s_body = std::remainder(lookYaw + viewYaw, 2 * kPi);
            s_viewMode = kViewLook;
        } else {
            if (s_viewMode != kViewFollow)
                s_heldYaw = aim::Scripted() || !shown || s_viewMode < 0 ? viewYaw : shownTaken;
            // A scripted camera's picture takes only its scene's straight ahead out of it (camera.cpp, sceneview.h: the
            // room's straight ahead shows its own yaw, less that; with "scenefacing 0" nothing), so the body and the walk
            // go by that, and the player's camera, should it come back before the look does, carries on from it. Held
            // from the hand as the follow began, the body was off by the hand's yaw, and the look after the cutscene
            // would have started from there. Going into one, the picture moves once by
            // the hand's yaw it was held with (the car's forward put at the room's), at its first scripted picture, not
            // at the game's own cut: in the drive the cut into the car (00:35:03.277) came 16 pictures of the player's
            // kind of camera before it (the last at .499), so the move shows a quarter of a second after the cut. Back
            // to the player's camera before the look, nothing moves (the held yaw stays 0); in the interrogation it's
            // once at each hand-over from the look.
            // (With a scene's straight ahead taken, sceneview.h, that's the yaw taken out of its scripted cameras, the scene's straight ahead: so
            // the player's camera comes back where the scene was shown. A mirrored one tells no picture body, and is shown about the same straight
            // ahead.)
            float sceneHeld = 0.0f;
            if (g_scriptedLogged && shown)
                s_heldYaw = shownTaken;
            else if (g_scriptedLogged && camera::SceneFacing(g_sceneNumber, sceneHeld))
                s_heldYaw = sceneHeld;
            if (ride.on)
                s_heldYaw = ride.yaw;  // (the yaw the picture takes out: on foot again the view goes on from it)
            if (shown)
                s_body = std::remainder(shownCamera + s_heldYaw, 2 * kPi);
            s_viewMode = kViewFollow;
        }
        s_haveBody = useHand && (s_haveBody || look || shown);
        if (!useHand)
            s_viewMode = -1;  // the head aiming, no view turn: started again once the hand aims
        // Walking goes where the head faces, not where the gun points (user, 2026-10-30): the game
        // walks along its own facing, which is the hand's yaw the view turn takes out while the look is
        // written, as ever. While mouse aim steers toward it (a scripted moment or a scene keep the held yaw, as before), the game's own facing, the
        // weapon camera as the game wrote it, against the picture's body (walkturn.h): the yaw the mod meant it to face was 90 degrees off a
        // player's for the 1 min 45 s after Semper Fidelis's climb-out (release 0.1.18, VDXR, 2026-12-03), and he walked sideways.
        float walkShift = 0.0f;  // how far the game faces off the yaw the walk went by before (lying, a scripted moment), for the walk under the head
        if (useHand) {
            float headYaw = 0.0f, headPitch = 0.0f;
            LookAngles(facing, headYaw, headPitch);
            walkturn::Frame walk;
            walk.head = headYaw;
            walk.look = look;
            walk.written = look && (seatView.on || aim::LookWritten());
            walk.hand = s_facingYaw;
            walk.held = s_heldYaw;
            walk.haveBody = s_haveBody && (look || shown);
            walk.body = s_body;
            float gamePitch = 0.0f;
            walk.haveGame = !walk.written && camera::GameWeaponAngles(walk.game, gamePitch);
            // Lying with his body behind the look, and in a scripted moment on foot, by where the game itself faces (pronelimit.h).
            const bool leads = !look && aim::Scripted() && pronelimit::On() && !g_cutscene && mountseat::State() == mountgun::State::kOnFoot;
            if (look ? walk.written && !seatView.on : leads)
                walk.faced = aim::GameFaces(walk.faces) || (leads && camera::GameWeaponAngles(walk.faces, gamePitch)), walk.leads = leads;
            const float walkTurn = walkturn::Turn(walk);
            input::SetMoveTurn(walkTurn);
            if (walkturn::ByFacing(walk))
                walkShift = std::remainder(walkTurn - walkturn::Before(walk), 2 * kPi);
            {
                static pronelimit::Walked s_walked;
                float eye[3] = {};
                const bool moment = leads || (walk.faced && look);
                const bool eyeKnown = (moment || s_walked.open) && !g_cutscene && skin::GameEyeWorld(eye);
                if (s_walked.Step(moment, walkturn::HeadLine(s_body, headYaw), pronelimit::g_stickX.load(std::memory_order_relaxed),
                                  pronelimit::g_stickY.load(std::memory_order_relaxed), eyeKnown && walk.haveBody, eye, GetTickCount64()))
                    Log("Walk: from the moment the game held his turn to %.0f s after it he walked %.1f m, %.1f degrees off where the head and the stick pointed on "
                        "average (right positive; the worst piece of 0.3 m %.1f)", pronelimit::kAfter / 1000.0f, s_walked.metres, s_walked.Off() * 57.29578f,
                        s_walked.worst * 57.29578f);
            }
            // Said when the walk's reference changes and the new one has held half a second, and while it goes by the game's facing, every 2 s at
            // most where the yaw it went by before has been 15 degrees or more off it for a second (longer than a search's hold of mouse aim; the
            // report's player: about 90).
            static int s_walkBy = -1, s_walkByNow = -1;
            static ULONGLONG s_walkBySince = 0, s_walkOffSince = 0, s_walkOffSaid = 0;
            const ULONGLONG walkNow = GetTickCount64();
            const int walkBy = walk.faced && walk.haveBody ? 3 : walk.written ? 0 : walkturn::ByGame(walk) ? 1 : 2;
            if (walkBy != s_walkByNow)
                s_walkByNow = walkBy, s_walkBySince = walkNow;
            if (walkBy != s_walkBy && walkNow - s_walkBySince >= 500) {
                s_walkBy = walkBy;
                Log("Walk: the stick's walk goes where the head looks by %s", walkBy == 0 ? "the look angles written (the yaw written less the hand's)"
                                                                         : walkBy == 1 ? "the game's own facing (its weapon camera, the look angles not written)"
                                                                         : walkBy == 3 ? (leads ? "the game's own facing (a scripted moment: the game turns him)"
                                                                                                : "where the game faces (lying, his body behind the look written)")
                                                                         : look        ? "mouse aim's yaw (the game's facing not read)"
                                                                                       : "the yaw the view holds (the game's facing not read)");
            }
            const float walkOff = std::fabs(std::remainder(walkTurn - walkturn::Before(walk), 2 * kPi)) * 57.29578f;
            if (walkBy != 1 || walkOff < 15.0f || tankrun::Driving())  // (nobody walks in the tank)
                s_walkOffSince = 0;
            else if (!s_walkOffSince)
                s_walkOffSince = walkNow;
            if (s_walkOffSince && walkNow - s_walkOffSince >= 1000 && walkNow - s_walkOffSaid >= 2000) {
                s_walkOffSaid = walkNow;
                Log("Walk: the game faces %.0f degrees from the yaw %s; the walk goes by the game's", walkOff,
                    look ? "mouse aim steers it to (it hasn't followed it for a second)" : "the view holds out of its camera");
            }
        } else {
            input::SetMoveTurn(0.0f);
        }
        // (In the jet's back seat whether or not a hand aims: its picture is the head's turn on the jet's frame, views.cpp, and needs the turn.)
        // (Never while the pod's one view is asked for: that camera is the game's own.)
        if ((useHand || seatView.on || jet == jetseat::Kind::kBack || fullcamrun::On() || tankrun::Driving()) && !podrun::OneView()) {
            camera::ViewTurn turn{{head.x, head.y, head.z, head.w}, s_heldYaw};
            const bool middle = fullcamrun::Head(turn.head);  // (the pod's camera enlarged: its picture's middle, handed over so too)
            turn.smoothHead[0] = facing.x, turn.smoothHead[1] = facing.y, turn.smoothHead[2] = facing.z, turn.smoothHead[3] = facing.w;
            turn.currentYaw = viewYaw;
            turn.seat = seatView.on;
            turn.ride = ride.on;
            turn.rideYaw = ride.yaw;
            turn.hull = ride.on && mountseat::Hull(turn.hullRows);
            turn.sightOnGun = cockpit::SightOnGun(mountseat::Cockpit());
            if (turn.hull) {
                // Where he looks in the vehicle's own axes, for a gun that follows it: along the picture as it will be shown, levelled or not.
                float shown[9];
                std::memcpy(shown, turn.hullRows, sizeof(shown));
                cockpit::Steady(shown, static_cast<float>(mountseat::LevelHorizon()) / 100.0f);
                mountseat::NoteLook(cockpit::LookInHull(turn.hullRows, shown, cockpit::ToSeat(ride, cockpit::Q{head.x, head.y, head.z, head.w})));
                if (passenger) {
                    const float sy = std::sin(yaw / 2), cy = std::cos(yaw / 2), sp = std::sin(pitch / 2), cp = std::cos(pitch / 2);  // (the hand's aim in the room, as on foot)
                    const cockpit::Aim to = cockpit::LookInHull(turn.hullRows, shown, cockpit::ToSeat(ride, cockpit::Q{cy * sp, sy * cp, -sy * sp, cy * cp}));
                    float gameYaw = 0.0f, gamePitch = 0.0f;
                    const bool game = camera::SeatCameraAngles(gameYaw, gamePitch, 3000);  // (the weapon camera isn't always read in a seat; this one is told as it moves)
                    static cockpit::Aim now;  // (not told: as it last was, in the vehicle's axes)
                    if (game)
                        now = cockpit::GunInHull(turn.hullRows, gameYaw, gamePitch);
                    aim::PointSeated(to.right, to.up, game, now.right, now.up);
                    if (static ULONGLONG s_at = 0; GetTickCount64() - s_at >= 1000) {
                        s_at = GetTickCount64();
                        Log("Cockpit: the game's aim %.0f right, %.0f up of the vehicle's ahead; the hand's %.0f right, %.0f up%s", now.right / cockpit::kDeg, now.up / cockpit::kDeg,
                            to.right / cockpit::kDeg, to.up / cockpit::kDeg, game ? "" : " (the game's not known)");
                    }
                }
            }
            // (Levelled here too: the weapon camera is turned by these, and the arms and a gun must stay in the cabin as the picture shows it.)
            if (turn.hull)
                cockpit::Steady(turn.hullRows, static_cast<float>(mountseat::LevelHorizon()) / 100.0f);
            turn.rideAt[0] = ride.at.x, turn.rideAt[1] = ride.at.y, turn.rideAt[2] = ride.at.z;
            for (int i = 0; i < 3; ++i)
                turn.seatEye[i] = seatView.eye[i];
            g_viewTurnOn = true;
            // A cutscene's picture is kept still where the hand faced (the Views switch above, next frame), as
            // before 2026-10-31 night. Kept where the last picture showed the game's camera instead, the
            // interrogation's QTE fight was "completely upside down" (the user, 20:50; the cause isn't known yet:
            // camera.cpp logs the refused cameras' up and forward to tell). So it stays where the hand faced in a scene
            // whose scripted cameras took the head's straight ahead too (sceneview.h; the review of 32b5f2a: that rule's
            // undoing is for a run of the interrogation in the headset to judge first, never offline): the hand held
            // before the scene, near where the head faced.
            g_viewTurnYaw = s_facingYaw;
            turn.sceneNumber = g_sceneNumber;
            turn.haveLook = look;
            // (weapon.txt "scenestart 1" alone: no arm of the mod's in it, the scene's own turned with the head though the look is written. Never in a gun's seat,
            // whose arms are placed for each eye as they are: its look is the body's, written all along.)
            turn.sceneArms = !seatView.on && skin::SceneArmsNext();
            turn.lookYaw = lookYaw;
            turn.lookSign = lookSign;
            turn.nudging = aim::Nudging();
            // The head's place, for the game's cameras (headmove.h, where they're built), with this frame's turn.
            turn.headPlace[0] = (a.x + b.x) / 2;
            turn.headPlace[1] = (a.y + b.y) / 2;
            turn.headPlace[2] = (a.z + b.z) / 2;
            constexpr XrViewStateFlags kPlaceKnown = XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_POSITION_TRACKED_BIT;
            // (A replayed head's place is known as it is made: it goes into the cameras as a tracked one does, headless too.)
            turn.placeTracked = g_replay.thisFrame || (!headless && (viewState.viewStateFlags & kPlaceKnown) == kPlaceKnown);
            turn.facingYaw = (look ? s_facingYaw : s_heldYaw) - walkShift;
            turn.scriptedHint = g_cutscene || aim::Scripted();
            turn.poseId = ++g_poseSeq;
            g_poseById[g_poseSeq % kPoseRing][kLeftEye] = views[kLeftEye].pose;
            g_poseById[g_poseSeq % kPoseRing][kRightEye] = views[kRightEye].pose;
            for (int e = 0; middle && e < 2; ++e)
                fullcamrun::TurnPose(&head.x, turn.head, &g_poseById[g_poseSeq % kPoseRing][e].orientation.x);
            if (cabinrun::Out()) {  // (he sits back from the tank's sight: the next picture is its monitor's and looks where the sight looks, the head's own share as the rules say)
                XrPosef(&named)[2] = g_poseById[g_poseSeq % kPoseRing];
                cabin::Pose eyes[2] = {CabinPose(named[kLeftEye]), CabinPose(named[kRightEye])};
                cabinrun::Follow(turn.poseId, turn.head, turn.headPlace, eyes);
                for (int e = 0; e < 2; ++e)
                    named[e] = {{eyes[e].q.x, eyes[e].q.y, eyes[e].q.z, eyes[e].q.w}, {eyes[e].p.x, eyes[e].p.y, eyes[e].p.z}};
            }
            camera::SetViewTurn(&turn);
            // The picture's turn: the look yaw written against the controller's (camera.cpp).
            if (turn.haveLook)
                input::NoteTurnStep(1, turn.lookSign * turn.lookYaw - yaw);
            // Pictures turned from the game camera's own yaw (the hand's frozen) instead of the aim's: each hand-
            // over between the two moves the picture by the gap between them (the interrogation room's
            // "teleporting", 2026-10-31). Counted outside cutscenes (a scripted camera's picture takes only its scene's
            // straight ahead out, kept the whole scene: sceneview.h), logged once a second when there were any.
            {
                static int s_own = 0, s_pictures = 0, s_switches = 0;
                static bool s_lastLook = true;
                static ULONGLONG s_countedAt = 0;
                if (!g_cutscene) {
                    ++s_pictures;
                    s_own += turn.haveLook ? 0 : 1;
                    s_switches += turn.haveLook != s_lastLook ? 1 : 0;
                    s_lastLook = turn.haveLook;
                }
                const ULONGLONG now = GetTickCount64();
                if (now - s_countedAt >= 1000) {
                    if (s_own)
                        Log("View: %d of the last second's %d pictures turned from the game camera's own yaw, not the "
                            "aim's (%d hand-overs%s)",
                            s_own, s_pictures, s_switches, aim::Scripted() ? "; a scripted moment" : "");
                    s_countedAt = now;
                    s_own = s_pictures = s_switches = 0;
                }
            }
        } else {
            camera::SetViewTurn(nullptr);
            g_viewTurnOn = false;
        }
    }
    // Free hands: a cutscene or a scripted moment (as the bare arms' calm above, this frame's aim::Update done): nothing changes hands
    // meanwhile. Each frame, with or without head tracking; hands::Update takes it next frame. A fist fight's run too (input::QteFightLive, this
    // frame's Sync): its grips are the fight's, and a fight whose camera isn't scripted would otherwise leave every hold live (a let-go dropping the
    // gun, a squeeze drawing at a shoulder or taking a magazine: the audit of 2026-11-19).
    hands::SetScripted(g_cutscene || aim::Scripted() || input::QteFightHolds());  // (... till his gun is up again: sceneends.h FightOver)
    input::SetScripted(g_cutscene, aim::Scripted(), aim::ScriptedArmed());  // (the quick-time events on the grips: qte.h)
    skin::NoteHandOver({g_cutscene, g_cutscene && !g_scriptedLogged && g_unturnedLogged, g_sceneRaw, aim::Scripted(), input::QteFightHolds(), input::QteAnyLive() || input::QteKeyInPlay(), !headless});  // (sceneends.h)
    g_poseNewest = (g_poseNewest + 1) % kPoseHistory;
    // (In the tank's inside the pose its next picture is asked with, not the head's own.)
    const bool asked = cabinrun::Out() && g_viewTurnOn;
    for (int e = 0; e < 2; ++e)
        g_poseHistory[g_poseNewest][e] = asked ? g_poseById[g_poseSeq % kPoseRing][e] : views[e].pose;
    g_posesKept = std::min(g_posesKept + 1, kPoseHistory);

    const podscreen::Show show = podrun::Show();
    if (!headless && (show == podscreen::Show::kScreen || show == podscreen::Show::kHoldScreen)) {
        BuildPodScreen(back, desc, out, show == podscreen::Show::kScreen);
        return;
    }
    // Both eyes are needed for a projection layer; the very first frame shows nothing.
    if (headless || !g_eyeValid[kLeftEye] || !g_eyeValid[kRightEye])
        return;
    BuildProjection(out);
    // (The eyes' last picture held on into the pod's screen: told the field it was drawn with, not the one the game draws the pod with now.)
    for (int e = 0; e < 2; ++e) {
        if (pod)
            out.views[e].fov = g_eyesTold[e];
        else
            g_eyesTold[e] = out.views[e].fov;
    }
}

// Where each frame's time goes, logged once a second: the graphics card sat at 37% while the game
// ran at 55 fps, so the frame is waiting somewhere else.
struct FrameTiming {
    LARGE_INTEGER frequency{}, lastFrame{};
    double frame = 0, wait = 0, build = 0, end = 0;
    int frames = 0;
    ULONGLONG lastLog = 0;
    double Ms(const LARGE_INTEGER& a, const LARGE_INTEGER& b) const {
        return 1000.0 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(frequency.QuadPart);
    }
} g_timing;

// Handing a frame to SteamVR (xrEndFrame) took about 7 ms of every frame, even with nothing to
// show, while the game waited. With [stereo] async_handover=1 it happens on a thread of its own
// as the game makes its next frame, which waits for it only before starting the next frame's
// OpenXR calls. SteamVR then uses the game's graphics device from that thread too, so the device
// is switched to guarding itself against two threads.
struct Handover {
    std::thread thread;
    std::mutex mutex;
    std::condition_variable cv;
    bool started = false, pending = false, busy = false;
    FrameLayers layers;
    XrTime displayTime = 0;
    double ms = 0.0;
    int frames = 0;
} g_handover;

// The layers point into themselves: a copy must point into the copy.
void CopyLayers(const FrameLayers& from, FrameLayers& to) {
    to = from;
    to.projection.views = to.views;
    if (from.count && from.list[0] == reinterpret_cast<const XrCompositionLayerBaseHeader*>(&from.projection))
        to.list[0] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&to.projection);
    else if (from.count)
        to.list[0] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&to.quad);
    for (uint32_t i = 1; i < from.count && i < std::size(to.list); ++i) {
        for (int k = 0; k < 2; ++k)  // (the flat screen's laser, together mode's: its beam and dot)
            if (from.list[i] == reinterpret_cast<const XrCompositionLayerBaseHeader*>(&from.laser[k]))
                to.list[i] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&to.laser[k]);
    }
    // (A message over the game, buzzpanel.h, is a layer of its own: it may be the second, and stays as it is.)
    if (from.count > 1 && from.list[1] == reinterpret_cast<const XrCompositionLayerBaseHeader*>(&from.hint))
        to.list[1] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&to.hint);
}

void HandoverThread() {
    std::unique_lock lock(g_handover.mutex);
    for (;;) {
        g_handover.cv.wait(lock, [] { return g_handover.pending; });
        g_handover.pending = false;
        g_handover.busy = true;
        XrFrameEndInfo endInfo{XR_TYPE_FRAME_END_INFO};
        endInfo.displayTime = g_handover.displayTime;
        endInfo.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        endInfo.layerCount = g_handover.layers.count;
        endInfo.layers = g_handover.layers.list;
        lock.unlock();
        LARGE_INTEGER a, b;
        QueryPerformanceCounter(&a);
        LaserRefused(g_handover.layers, Check(xrEndFrame(g_session, &endInfo), "xrEndFrame"));
        QueryPerformanceCounter(&b);
        lock.lock();
        g_handover.busy = false;
        g_handover.ms += g_timing.Ms(a, b);
        ++g_handover.frames;
        g_handover.cv.notify_all();
    }
}

void WaitHandover() {
    if (!g_handover.started)
        return;
    std::unique_lock lock(g_handover.mutex);
    g_handover.cv.wait(lock, [] { return !g_handover.pending && !g_handover.busy; });
}

void StartHandover(const FrameLayers& layers, XrTime displayTime) {
    if (!g_handover.started) {
        ID3D11Multithread* guard = nullptr;
        if (SUCCEEDED(g_device->QueryInterface(IID_PPV_ARGS(&guard)))) {
            guard->SetMultithreadProtected(TRUE);
            guard->Release();
        }
        g_handover.thread = std::thread(HandoverThread);
        g_handover.thread.detach();  // lives as long as the game
        g_handover.started = true;
        Log("Handover: xrEndFrame now runs on its own thread (async_handover=1)");
    }
    std::lock_guard lock(g_handover.mutex);
    CopyLayers(layers, g_handover.layers);
    g_handover.displayTime = displayTime;
    g_handover.pending = true;
    g_handover.cv.notify_all();
}

void RenderFrame(IDXGISwapChain* swap) {
    g_shownChain = swap;
    LARGE_INTEGER t0, t1, t2, t3;
    if (!g_timing.frequency.QuadPart)
        QueryPerformanceFrequency(&g_timing.frequency);
    QueryPerformanceCounter(&t0);
    if (g_timing.lastFrame.QuadPart)
        g_timing.frame += g_timing.Ms(g_timing.lastFrame, t0);
    g_timing.lastFrame = t0;

    ID3D11Texture2D* back = nullptr;
    if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back))))
        return;
    D3D11_TEXTURE2D_DESC desc;
    back->GetDesc(&desc);

    if (g_resizePending || desc.Width != g_scWidth || desc.Height != g_scHeight || desc.Format != g_scSourceFormat) {
        DestroySwapchains();
        CreateSwapchains(desc);
        g_resizePending = false;
    }

    // The last frame's handover (async_handover) must be done before this frame begins.
    const bool async = config::Get().asyncHandover;
    launchreport::Inside(launchreport::kHandingOver);  // where the drawing thread is, for the launch report's watch
    WaitHandover();
    // Blocks until the headset wants a new frame, so the game is paced to the display.
    XrFrameState frame{XR_TYPE_FRAME_STATE};
    XrFrameWaitInfo waitInfo{XR_TYPE_FRAME_WAIT_INFO};
    XrFrameBeginInfo beginInfo{XR_TYPE_FRAME_BEGIN_INFO};
    launchreport::Inside(launchreport::kWaitingForHeadset);
    XrResult result = xrWaitFrame(g_session, &waitInfo, &frame);
    const char* call = "xrWaitFrame";
    bool begun = Check(result, call);
    if (begun) {
        call = "xrBeginFrame";
        result = xrBeginFrame(g_session, &beginInfo);
        begun = Check(result, call);
    }
    launchreport::Inside(launchreport::kInGame);
    if (!begun) {
        // (XR_ERROR_SESSION_LOST or XR_ERROR_INSTANCE_LOST with no loss event: lost for good all the same, nothing kept down from here; said once.)
        if (!g_lostByResult.lost && inputrules::NoteResult(g_lostByResult, static_cast<int>(result)))
            Log("OpenXR: %s says the session is lost for good, with no loss event (SteamVR crashed, or the headset's link gone?): nothing is kept held "
                "down for it from here",
                call);
        input::LetGo(SessionLost());
        back->Release();
        return;
    }
    g_lastBegunMs = GetTickCount64();  // (the VR runtime still giving frames: Page Up / Page Down's SessionFocused)
    QueryPerformanceCounter(&t1);
    launchreport::Picture(back, god::PlayerClientSoldier() != 0);  // the launch report's step 8: in a level, the picture not black

    // How evenly the frames come, once a second: the time between coming out of xrWaitFrame, and the step of the display times the runtime gives. An average of 13.9 ms says nothing of these.
    {
        static LARGE_INTEGER s_lastOut{}, s_paceFrom{};
        static XrTime s_lastDisplay = 0;
        static double s_gapLow = 1e9, s_gapHigh = 0.0, s_stepLow = 1e9, s_stepHigh = 0.0;
        static uint32_t s_uneven = 0, s_doubled = 0, s_frames = 0, s_shown = 0;
        static ULONGLONG s_logged = 0;
        if (s_lastOut.QuadPart) {
            const double gap = g_timing.Ms(s_lastOut, t1), step = static_cast<double>(frame.predictedDisplayTime - s_lastDisplay) / 1e6;
            s_gapLow = std::min(s_gapLow, gap), s_gapHigh = std::max(s_gapHigh, gap);
            s_stepLow = std::min(s_stepLow, step), s_stepHigh = std::max(s_stepHigh, step);
            s_uneven += std::fabs(gap - 13.89) > 2.0;
            s_doubled += step > 20.0 || step < 8.0;
            ++s_frames;
            s_shown += frame.shouldRender ? 1u : 0u;
        }
        s_lastOut = t1;
        s_lastDisplay = frame.predictedDisplayTime;
        if (const ULONGLONG now = GetTickCount64(); now - s_logged >= 1000) {
            // (The view through a scope's frame-rate guard, scopegov.h: this second's frames, its own length between the frame that closed the last
            // one and this one (the frames counted are the gaps between them: frames over that time is the rate at any refresh, to a timer's
            // fraction), and whether they went to the headset; a second longer than 1.5 s, a load's or a stall's, is no second of play. Not the
            // late count below: "off by a frame" is reckoned against 72 Hz.)
            const bool whole = s_logged && now - s_logged < 1500;
            const double paceMs = s_paceFrom.QuadPart ? g_timing.Ms(s_paceFrom, t1) : 0.0;
            scopeview::NotePace(static_cast<int>(s_frames), paceMs,
                                whole && s_frames && s_shown * 2 > s_frames && g_sessionState == XR_SESSION_STATE_FOCUSED);
            if (const fardetail::Said said = fardetail::NotePace(static_cast<int>(s_frames), paceMs,
                                                                 whole && s_frames && s_shown * 2 > s_frames && g_sessionState == XR_SESSION_STATE_FOCUSED &&
                                                                     god::PlayerClientSoldier(),  // (no load's second: the game's loading screens run at 30)
                                                                 frame.predictedDisplayPeriod > 0 ? 1e9 / static_cast<double>(frame.predictedDisplayPeriod) : 0.0,
                                                                 god::SoldierSerial());
                said != fardetail::Said::kNothing)
                Log(said == fardetail::Said::kBack ? "Far detail: %.2f times again after the load"
                                                   : "Far detail: 3 seconds of too few pictures: down to %.2f times",
                    fardetail::Now());
            static hzhint::State s_hz;
            if (playerfix::HzHint() && whole && s_shown * 2 > s_frames && g_sessionState == XR_SESSION_STATE_FOCUSED && god::PlayerClientSoldier())
                if (const hzhint::Hint h = hzhint::Second(s_hz, static_cast<int>(s_frames), paceMs, static_cast<double>(frame.predictedDisplayPeriod) / 1e6); h.say)
                    launchreport::Line("the headset asks for %.0f pictures a second and the game makes %.0f, so many are shown twice (it looks doubled as you "
                                       "turn). %s",
                                       h.hz, h.made, hzhint::Advice(h.hz));
            s_paceFrom = t1;
            s_logged = now;
            Log("Pace: out of xrWaitFrame every %.1f to %.1f ms (%u frames over 2 ms off), the display times %.1f to %.1f ms apart (%u off by a frame)", s_gapLow, s_gapHigh, s_uneven, s_stepLow, s_stepHigh, s_doubled);
            s_gapLow = s_stepLow = 1e9;
            s_gapHigh = s_stepHigh = 0.0;
            s_uneven = s_doubled = 0;
            s_frames = s_shown = 0;
        }
    }

    // Frames asked for again (the headset back on): the head's place starts afresh, as with a recenter, this height standing. The
    // room stays as it was, and so do the aim and the hands.
    // Off for over a second, a scene going on takes its straight ahead again too, from the head as it comes back (sceneview.h). Scenes are counted only
    // while frames are asked for (BuildStereo), so one that began meanwhile was shown at the yaw the head had as the headset came off, or at the scene's
    // before it, to its very end: Fear No Evil's fall 95 degrees aside, 2026-12-23 09:21:40. The filter afresh with it: its lead took the first
    // picture after that step 16 degrees too far.
    static bool s_asked = false;
    static ULONGLONG s_askedAt = 0;  // the last frame asked for
    if (frame.shouldRender && !s_asked) {
        headmove::NoteRecentered();
        if (GetTickCount64() - s_askedAt > 1000) {
            g_poseFilterFresh = true;
            sceneview::NewScene(g_scenes);
            g_sceneNumber = g_scenes.number;
        }
    }
    s_asked = frame.shouldRender;
    if (s_asked)
        s_askedAt = GetTickCount64();

    // The runtime's own recenter (spacechange.h): the mod's own then too, once the runtime's poses are in its moved space, so the two never add up.
    if (spacechange::Due(g_spaceChange, frame.predictedDisplayTime)) {
        g_recenterPending = true;
        Log("Recenter: after the VR runtime's own recenter");
    }
    if (g_recenterPending)
        Recenter(frame.predictedDisplayTime);
    PlaceTheater(frame.predictedDisplayTime);
    const XrTime locatedFor = frame.predictedDisplayTime + static_cast<XrTime>(camera::PoseTry(2) * 1e6f);  // weapon.txt "poseahead": camera.h
    g_frameShownAt = frame.predictedDisplayTime;  // (the head replay's clock)
    CabinBegin(frame, locatedFor);  // (the tank's inside: before the controllers, whose sticks and grips are partly its own there)
    PollHeadTest();
    input::Sync(g_session, g_space, locatedFor);
    input::FeelGame();  // (the game's rumble and the hits taken, in the controllers)
    input::Record(g_session, g_viewSpace, g_localSpace, locatedFor);  // (weapon.txt "inputrec 1")
    cabinrun::Settle();
    const bool headless = WorkedHeadless(frame.shouldRender);
    // Each stretch of headless frames said as it begins (the frame before not worked headless, or none for over a second: the session stopped
    // meanwhile): their eyes a standing level head's (BuildStereo), wherever the headset last looked.
    {
        static ULONGLONG s_headlessAt = 0;  // the last headless frame's time (0: the frame before wasn't one)
        const ULONGLONG headlessNow = headless ? GetTickCount64() : 0;
        if (headless && (!s_headlessAt || headlessNow - s_headlessAt > 1000)) {
            const float up = input::StandInPitch() * (180.0f / kPi);
            char tilt[64] = "";
            if (up != 0.0f)
                std::snprintf(tilt, sizeof(tilt), ", then %.0f degrees %s by standin", std::fabs(up), up > 0.0f ? "up" : "down");
            Log("Headset: headless frames (%s, the stand-in on) from a standing level head (eyes at 1.6 m, looking ahead%s), not the eyes as last seen",
                g_forceHeadless.load(std::memory_order_relaxed) ? "weapon.txt forceheadless 1" : "the headset not asking for frames", tilt);
        }
        s_headlessAt = headlessNow;
    }
    // (Today's rule; in a gun's seat UpdateTurn takes the stick directly whatever this says, never as mouse X by the turn thread: the mouse's X turns the
    // ring there. mountgun::RouteStick, tested offline.)
    input::UpdateTurn(g_turnDirect && (frame.shouldRender || headless) && config::Get().mode == config::Mode::Stereo && config::Get().headTracking);
    depth3d::Probe();

    FrameLayers layers;
    g_viewsLocatedNow = false;  // (BuildStereo says so when it locates this frame's eyes)
    if (frame.shouldRender && g_scWidth && !headless) {
        if (config::Get().mode == config::Mode::Stereo) {
            BuildStereo(back, desc, locatedFor, layers);
        } else {
            BuildTheater(back, desc, layers);
            MenuLaser(layers, locatedFor);
            // Together mode on the flat screen (the deploy and customize screens): the pose still goes out, for the customize
            // screen's soldier that mirrors the player (issue #2). The head located here, as BuildStereo locates it for its eyes.
            if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether && g_viewSpace != XR_NULL_HANDLE) {
                XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
                if (XR_SUCCEEDED(xrLocateSpace(g_viewSpace, g_space, locatedFor, &head)) &&
                    (head.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) && (head.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT))
                    PublishPose(head.pose);
            }
        }
    } else if (g_scWidth && config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestDepth) {
        PreviewDepth3D(back, desc);
    } else if (headless) {
        BuildStereo(back, desc, locatedFor, layers, true);
        layers.count = 0;
    } else if (g_scWidth && config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestViews) {
        depth3d::SaveIfAsked(g_device, back, L"eye_both.bmp");  // with the headset idle too
    }
    // The game's films (filmwatch.h): told from play each frame, headset or not; with weapon.txt "filmscreen 1" the headset gets one on a screen in
    // the room in place of the eyes (the eyes' layers as before when it can't be had: no swapchain, no head located for a frame of this film yet).
    // (By the count alone only in a level, the player's soldier there: never the menus, where the window's picture is what the mouse clicks on.)
    const bool perEyeViews = config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestViews;
    // (The first level's film after a launch begins in the flat view, before the soldier who switches it to per-eye play: on the same screen from there on.)
    const bool filmFlat = config::Get().mode != config::Mode::Stereo && g_filmScreen.load(std::memory_order_relaxed);
    if (filmFlat && frame.shouldRender && g_scWidth && !(g_film.on && g_filmPlacing.placed))
        LocateFilmHead(locatedFor);
    if (lensfitrun::On() && g_viewSpace && (config::Get().mode != config::Mode::Stereo || !g_viewsLocatedNow))
        LocateLenses(locatedFor);
    FilmStep(perEyeViews && views::RightEyeAtLeft() && !podrun::Busy(), god::PlayerClientSoldier() != 0, filmFlat,
             perEyeViews && !views::RightEyeAtLeft() && !podrun::Busy());  // (the jet's pod's one view is no film)
    const bool filmOnScreen = g_film.on && g_filmScreen.load(std::memory_order_relaxed) && (perEyeViews || filmFlat);
    if (filmOnScreen && frame.shouldRender && g_scWidth && !headless)
        BuildFilm(back, desc, layers);
    if (layers.count && layers.count < std::size(layers.list))
        if (const auto* message = buzzpanel::Layer(g_session, g_viewSpace, g_device))
            layers.list[layers.count++] = message;
    layers.count += vrmenu::Layers(g_session, g_space, g_viewSpace, g_device, g_scFormat, config::Get().mode == config::Mode::Theater ? &layers.quad : nullptr,
                                   layers.list + layers.count,
                                   filmOnScreen ? -1 : layers.count ? static_cast<int>(std::size(layers.list)) - static_cast<int>(layers.count) : 0);
    if (g_cardsWait)
        LateCards(nullptr);  // (no eyes made this frame)
    gputime::Stamp(gputime::kSubmitted);

    QueryPerformanceCounter(&t2);
    if (async) {
        StartHandover(layers, frame.predictedDisplayTime);
    } else {
        XrFrameEndInfo endInfo{XR_TYPE_FRAME_END_INFO};
        endInfo.displayTime = frame.predictedDisplayTime;
        endInfo.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        endInfo.layerCount = layers.count;
        endInfo.layers = layers.list;
        launchreport::Inside(launchreport::kHandingOver);
        LaserRefused(layers, Check(xrEndFrame(g_session, &endInfo), "xrEndFrame"));
        launchreport::Inside(launchreport::kInGame);
    }
    if (layers.count)
        launchreport::HeadsetFrame();

    // The window, and OBS's game capture with it: one eye's view instead of both side by side, now the headset has
    // the frame (streamview.cpp). From where the left eye's picture was drawn for, steadied; with the headset
    // idle, the middle of the picture. Its field of view is one eye's half whether or not the headset had the frame
    // (g_sideBySide is set only when it did: idle, the eye was taken for the whole window and the view came out
    // twice as wide as it should, "it looks stretched", the user, 2026-11-01).
    if (podrun::Shown() && g_scWidth) {
        PodWindow(back, desc);
    } else if (config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestViews && (views::Active() || filmOnScreen) && g_scWidth) {
        const bool posed = frame.shouldRender && g_sideBySide && g_eyeValid[kLeftEye];
        // (A film on its screen: the window shows the film fitted in, not the left eye's half of it.)
        if (filmOnScreen) {
            const filmwatch::Rect r = filmwatch::FilmRect(static_cast<int>(desc.Width), static_cast<int>(desc.Height));
            streamview::DrawFilm(g_device, back, r.x, r.y, r.width, r.height);
        } else if (g_load.on) {
            // (A loading screen shown whole: the middle half the eyes get, and the middle of that.)
            streamview::Draw(g_device, back, nullptr, GameFov(true), loadeye::MiddleRect(static_cast<int>(desc.Width), static_cast<int>(desc.Height)).x);
        } else {
            streamview::Draw(g_device, back, posed ? &g_eyePose[kLeftEye].orientation : nullptr, EyeFov(kLeftEye, GameFov(true)));
        }
        vrmenu::Window(g_device, back);  // (a menu up: the menu, as big as the window)
    }

    back->Release();
    QueryPerformanceCounter(&t3);
    g_timing.wait += g_timing.Ms(t0, t1);
    g_timing.build += g_timing.Ms(t1, t2);
    g_timing.end += g_timing.Ms(t2, t3);
    ++g_timing.frames;
    ULONGLONG now = GetTickCount64();
    if (now - g_timing.lastLog >= 1000 && g_timing.frames) {
        double n = g_timing.frames;
        Log("Frame timing (ms per frame): whole frame %.1f, of it waiting for the headset %.1f, our copy %.1f, "
            "handing over %.1f; %d frames",
            g_timing.frame / n, g_timing.wait / n, g_timing.build / n, g_timing.end / n, g_timing.frames);
        perfinfo::LogStats();
        if (async) {
            std::lock_guard lock(g_handover.mutex);
            if (g_handover.frames)
                Log("Handover: xrEndFrame took %.1f ms on its own thread", g_handover.ms / g_handover.frames);
            g_handover.ms = 0.0;
            g_handover.frames = 0;
        }
        g_timing = FrameTiming{g_timing.frequency, g_timing.lastFrame};
        g_timing.lastLog = now;
    }
}

// No VR session running (none started yet, or the runtime gone): in per-eye stereo (a level) the game's picture holds both eyes side by side,
// and the window showed them as they are (a player's report, 2026-12-03: VR never started, and his monitor, which Virtual Desktop streamed to
// him, showed the two eyes: "The game doesn't start in VR"). The window shows the left eye alone instead, as the stream view does with a
// session (streamview::DrawIdle: the middle of its picture, whatever the stream view's switch), and once 5 s of a level have gone by without a
// session the launch report says the headset isn't connected yet and what to try. From the session's first frame on, all as before
// (RenderFrame's own stream view).
bool PerEyeNoSession() {
    return config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestViews && views::Active() && g_device && !(g_running && !g_failed);
}

void DrawNoHeadset(IDXGISwapChain* swap) {
    static ULONGLONG s_since = 0;  // when a level was first drawn without a session (0: not now)
    static bool s_asked = false;   // the launch report asked about this stretch without a session (once each)
    if (!PerEyeNoSession()) {
        s_since = 0;
        s_asked = false;
        return;
    }
    ID3D11Texture2D* back = nullptr;
    if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back))))
        return;
    D3D11_TEXTURE2D_DESC desc;
    back->GetDesc(&desc);
    // (A film with "filmscreen 1": whole in the window here too, no half of it, whatever the stream view's switch.)
    bool film = false;
    if (g_filmScreen.load(std::memory_order_relaxed)) {
        g_viewsLocatedNow = false;
        FilmStep(views::RightEyeAtLeft() && !podrun::Busy(), god::PlayerClientSoldier() != 0);
        film = g_film.on;
        if (film) {
            const filmwatch::Rect r = filmwatch::FilmRect(static_cast<int>(desc.Width), static_cast<int>(desc.Height));
            streamview::DrawFilm(g_device, back, r.x, r.y, r.width, r.height, true);
        }
    }
    // (A loading screen shown whole, weapon.txt "loadeye 1": from the window's middle half, not the left eye's.)
    const int from = g_load.on ? loadeye::MiddleRect(static_cast<int>(desc.Width), static_cast<int>(desc.Height)).x : 0;
    if (!film)
        streamview::DrawIdle(g_device, back, GameFovFor(desc.Width / 2.0f, static_cast<float>(desc.Height)), from);
    back->Release();
    const ULONGLONG now = GetTickCount64();
    if (!god::PlayerClientSoldier()) {
        s_since = 0;
        return;
    }
    if (!s_since)
        s_since = now;
    if (now - s_since >= 5000 && !s_asked) {
        s_asked = true;
        launchreport::NoHeadsetYet(g_failed);
    }
}

// ---- VR back by itself after a lost session (relink.h; weapon.txt "relink 1") ----

// Virtual Desktop's libraries kept in the process: the OpenXR loader lets go of the runtime with its instance, and their unloading after a session has
// crashed a game (exitrules.h: 0xC0000409 in their clean-up).
void KeepVdLibraries() {
    HMODULE modules[512];
    DWORD bytes = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &bytes))
        return;
    for (DWORD i = 0; i < std::min<DWORD>(bytes / sizeof(HMODULE), 512); ++i) {
        wchar_t path[MAX_PATH] = L"";
        GetModuleFileNameW(modules[i], path, MAX_PATH);
        const wchar_t* name = wcsrchr(path, L'\\');
        HMODULE kept = nullptr;
        if (name && _wcsnicmp(name + 1, L"VirtualDesktop", 14) == 0)
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN, path, &kept);
    }
}

// SteamVR's server: its process, 0 when it isn't running.
uint32_t SteamVrServer() {
    HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (all == INVALID_HANDLE_VALUE)
        return 0;
    PROCESSENTRY32W p{};
    p.dwSize = sizeof(p);
    uint32_t server = 0;
    for (BOOL more = Process32FirstW(all, &p); more && !server; more = Process32NextW(all, &p))
        if (_wcsicmp(p.szExeFile, L"vrserver.exe") == 0)
            server = p.th32ProcessID;
    CloseHandle(all);
    return server;
}

// The lost session and all that was made from it taken down, so TryInit may make a new one. False: a buzz is still in the runtime's hands (tried again).
bool DropSession() {
    WaitHandover();
    if (!input::DropSession())
        return false;
    DestroySwapchains();
    vrmenu::Drop();
    KeepVdLibraries();
    if (g_session)
        xrDestroySession(g_session);
    if (g_instance)
        xrDestroyInstance(g_instance);
    g_instance = XR_NULL_HANDLE;
    g_system = XR_NULL_SYSTEM_ID;
    g_session = XR_NULL_HANDLE;
    g_localSpace = g_space = g_viewSpace = XR_NULL_HANDLE;
    g_running = g_failed = false;
    g_lostByResult = {};
    g_sessionState = XR_SESSION_STATE_UNKNOWN;
    g_lastBegunMs = 0;
    g_haveLastViews = false;
    g_podImage = XR_NULL_HANDLE;  // (the pod's last picture went with its swapchain)
    g_spaceChange = {};
    g_recenterPending = true;  // (the new session's room has an origin of its own)
    return true;
}

// Once a frame, before the session's own work: true, no try for a session now.
bool RelinkStep() {
    if (g_lostByResult.lost)
        relink::Lost(g_relink, relink::How::kLost, GetTickCount64());
    if (g_relink.how == relink::How::kNone)
        return false;
    static ULONGLONG s_looked = 0;
    static uint32_t s_server = 0;
    static bool s_said = false;
    const ULONGLONG now = GetTickCount64();
    const bool steamVr = g_xrCheck.kind == xrcheck::Runtime::kSteamVr;
    if (g_session && g_relink.dropped) {
        Log("VR is back: a new session after the lost one, %.0f s after it was lost", (now - g_relink.at) / 1000.0);
        relink::Back(g_relink, now);
        if (g_failed || g_lostByResult.lost)  // (lost again in its first frame)
            relink::Lost(g_relink, relink::How::kLost, now);
        return false;
    }
    if (!playerfix::Relink())
        return g_relink.dropped;  // (switched off after the old session was taken down: no new one, till it's on again)
    if (steamVr && !g_relink.noted)
        relink::Note(g_relink, SteamVrServer());
    if (relink::NeedsLook(g_relink, steamVr) && now - s_looked >= relink::kLookMs) {
        s_looked = now;
        s_server = SteamVrServer();
    }
    switch (relink::Step(g_relink, now, steamVr, s_server)) {
    case relink::Do::kDrop:
        if (!DropSession())
            return true;
        relink::Dropped(g_relink);
        s_looked = 0, s_said = false;
        g_noVrCause = novr::Cause::kLost;
        Log("VR lost: the old session is taken down%s; a new one is tried every 5 s%s (weapon.txt \"relink\")",
            g_relink.how == relink::How::kQuit ? " (the VR runtime asked the game to leave VR)" : "",
            steamVr ? (g_relink.how == relink::How::kQuit ? " once SteamVR has closed and runs again" : " while SteamVR runs") : "");
        return true;
    case relink::Do::kWait:
        if (g_relink.dropped && !s_said) {
            s_said = true;
            Log("VR lost: no try now: %s", steamVr ? (s_server ? "SteamVR asked the game to leave and hasn't closed yet" : "SteamVR isn't running (the mod never starts it)")
                                                   : "the VR runtime asked the game to leave a moment ago");
        }
        return true;
    case relink::Do::kTry:
        s_said = false;
        return false;
    case relink::Do::kNothing:
        break;
    }
    if (g_relink.gaveUp && !s_said) {
        s_said = true;
        g_failed = true;
        Log("VR lost: %d sessions lost within %.0f s of coming back: left alone for the rest of this run", g_relink.quick, relink::kQuickMs / 1000.0);
    }
    return false;
}

// The box on the monitor while there is no VR (novr.h, novrbox.cpp; weapon.txt "novrbox 1"), and one sound of the game's with it.
void NoVrStep(IDXGISwapChain* swap) {
    static novr::State s_box;
    static ULONGLONG s_soundTill = 0;
    const bool on = playerfix::NoVrBox();
    if (!on && !s_box.since)
        return;
    const ULONGLONG now = GetTickCount64();
    const bool lost = g_relink.how != relink::How::kNone || g_lostByResult.lost;
    const novr::Cause cause = lost ? novr::Cause::kLost : g_noVrCause;
    switch (novr::Step(s_box, on, g_session && !g_failed && !lost, cause, novrbox::Closed(), now)) {
    case novr::Do::kShow: {
        DXGI_SWAP_CHAIN_DESC desc{};
        swap->GetDesc(&desc);
        const bool back = playerfix::Relink() && !g_relink.gaveUp;
        const novr::Words words = novr::Text(cause, g_xrCheck.kind, lost ? back : !g_failed, g_xrCheck.problem, g_xrCheck.todo);
        novrbox::Show(words, desc.OutputWindow);
        s_soundTill = now + 10000;
        Log("No headset: the box shown on the monitor: %s | %s | %s", words.title.c_str(), words.what.c_str(), words.todo.c_str());
        break;
    }
    case novr::Do::kHide:
        novrbox::Hide();
        s_soundTill = 0;
        Log("No headset: the box is gone (%s)", g_session && !g_failed ? "VR is there" : novrbox::Closed() ? "clicked away" : "shown long enough, or switched off");
        break;
    case novr::Do::kNothing:
        break;
    }
    // (The clips are made at the mod's first start: the sound as soon as one is there, for 10 s.)
    if (s_soundTill && now < s_soundTill)
        for (const char* name : {"bolt_g3a3", "bolt_rpk", "dry_m320"})
            if (sounds::Ready(name)) {
                sounds::Play(name, 0.0f);
                s_soundTill = 0;
                break;
            }
}

}

namespace vr {

void SetHalfEye(bool on) {
    if (g_halfEye.exchange(on) != on)
        Log("Headset: the left eye %s", on ? "at half rate, every other frame the one before (a test)" : "at full rate");
}

void SetForceHeadless(bool on) {
    if (g_forceHeadless.exchange(on) != on)
        Log("Headset: %s", on ? "frames worked headless while the stand-in is on, the headset awake or not (a test: nothing handed to it)"
                              : "frames handed to the headset again whenever it asks");
}

bool ForceHeadless() {
    return g_forceHeadless.load(std::memory_order_relaxed);
}

HWND g_outputWindow = nullptr;  // the game's window (MenuPointer, each frame): the cursor's crosshair is drawn by it

// Together mode's flat screen: a crosshair at the cursor's place, drawn into the back buffer before it goes to the headset (issue #8:
// BF3's menus use Windows' hardware cursor, which is never in the picture). D3D11.1 ClearView rectangles: no shaders, no state.
void DrawCursor(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, ID3D11Device* device) {
    if (togetherpolicy::Current() != togetherpolicy::Mode::kTogether || !g_outputWindow || !device)
        return;
    POINT at{};
    RECT client{};
    if (!GetCursorPos(&at) || !ScreenToClient(g_outputWindow, &at) || !GetClientRect(g_outputWindow, &client) || client.right <= 0 ||
        client.bottom <= 0 || at.x < 0 || at.y < 0 || at.x >= client.right || at.y >= client.bottom)
        return;
    // (The view is made and let go within the frame: one held across frames keeps a reference on the back buffer, and the game's
    // ResizeBuffers then fails: the game stalled at each window resize, 2026-12-01.)
    static bool s_failed = false;
    D3D11_RENDER_TARGET_VIEW_DESC rd{};
    rd.Format = desc.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS      ? DXGI_FORMAT_R8G8B8A8_UNORM
                : desc.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS    ? DXGI_FORMAT_B8G8R8A8_UNORM
                : desc.Format == DXGI_FORMAT_R10G10B10A2_TYPELESS ? DXGI_FORMAT_R10G10B10A2_UNORM
                                                                  : desc.Format;
    rd.ViewDimension = desc.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
    ID3D11RenderTargetView* s_rtv = nullptr;
    if (FAILED(device->CreateRenderTargetView(back, &rd, &s_rtv)) || !s_rtv) {
        if (!std::exchange(s_failed, true))
            Log("Menu pointer: the picture takes no crosshair (format %d)", static_cast<int>(desc.Format));
        return;
    }
    ID3D11DeviceContext* context = nullptr;
    device->GetImmediateContext(&context);
    ID3D11DeviceContext1* context1 = nullptr;
    if (context && SUCCEEDED(context->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&context1)))) {
        const LONG x = static_cast<LONG>(static_cast<double>(at.x) * desc.Width / client.right);
        const LONG y = static_cast<LONG>(static_cast<double>(at.y) * desc.Height / client.bottom);
        const LONG s = std::max<LONG>(8, static_cast<LONG>(desc.Height / 110));  // the arms' half length
        const LONG t = std::max<LONG>(1, s / 6);                                  // half the bars' thickness
        const D3D11_RECT outline[2] = {{x - s - 2, y - t - 2, x + s + 2, y + t + 2}, {x - t - 2, y - s - 2, x + t + 2, y + s + 2}};
        const D3D11_RECT inner[2] = {{x - s, y - t, x + s, y + t}, {x - t, y - s, x + t, y + s}};
        const float black[4] = {0, 0, 0, 1}, white[4] = {1, 1, 1, 1};
        context1->ClearView(s_rtv, black, outline, 2);
        context1->ClearView(s_rtv, white, inner, 2);
        context1->Release();
    }
    if (context)
        context->Release();
    s_rtv->Release();
}

// Together mode, the game's window not in front (issue #13): red bands at the picture's top and bottom, in the headset's view and the
// flat screen alike (drawn into the back buffer before the headset's copy), for as long as it lasts. The game takes the mod's key presses
// (crouch, use, reload) only with its window in front; without a sign, a lost focus looked like the mod not working. A line in the log
// when it goes and comes back.
void DrawFocusBands(IDXGISwapChain* swap) {
    if (togetherpolicy::Current() != togetherpolicy::Mode::kTogether)
        return;
    DXGI_SWAP_CHAIN_DESC sd{};
    if (FAILED(swap->GetDesc(&sd)) || !sd.OutputWindow)
        return;
    const bool lost = GetForegroundWindow() != sd.OutputWindow;
    static bool s_lost = false;
    if (lost != s_lost) {
        s_lost = lost;
        Log("Focus: the game's window %s", lost ? "is not in front: its keys go nowhere (red bands in the picture till it's back)" : "is in front again");
    }
    if (!lost)
        return;
    ID3D11Texture2D* back = nullptr;
    if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back))) || !back)
        return;
    D3D11_TEXTURE2D_DESC desc{};
    back->GetDesc(&desc);
    ID3D11Device* device = nullptr;
    back->GetDevice(&device);
    D3D11_RENDER_TARGET_VIEW_DESC rd{};
    rd.Format = desc.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS      ? DXGI_FORMAT_R8G8B8A8_UNORM
                : desc.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS    ? DXGI_FORMAT_B8G8R8A8_UNORM
                : desc.Format == DXGI_FORMAT_R10G10B10A2_TYPELESS ? DXGI_FORMAT_R10G10B10A2_UNORM
                                                                  : desc.Format;
    rd.ViewDimension = desc.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
    ID3D11RenderTargetView* rtv = nullptr;  // (made and let go within the frame: one held across frames broke ResizeBuffers)
    if (device && SUCCEEDED(device->CreateRenderTargetView(back, &rd, &rtv)) && rtv) {
        ID3D11DeviceContext* context = nullptr;
        device->GetImmediateContext(&context);
        ID3D11DeviceContext1* context1 = nullptr;
        if (context && SUCCEEDED(context->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&context1)))) {
            // (a twelfth of the height from the middle out to each edge would cover the view; bands a twentieth high, top and bottom,
            // where each eye's picture is: both halves of a side-by-side one)
            const LONG band = std::max<LONG>(4, static_cast<LONG>(desc.Height / 20));
            const LONG w = static_cast<LONG>(desc.Width), h = static_cast<LONG>(desc.Height);
            const D3D11_RECT bands[2] = {{0, 0, w, band}, {0, h - band, w, h}};
            const float red[4] = {0.8f, 0.05f, 0.05f, 1.0f};
            context1->ClearView(rtv, red, bands, 2);
            context1->Release();
        }
        if (context)
            context->Release();
        rtv->Release();
    }
    if (device)
        device->Release();
    back->Release();
}

// Together mode's menu pointer (issue #1, menupointer.h): on the flat screen (the deploy screen after a death), the right
// controller's aim puts the game's cursor where it points; its trigger is the left mouse button already (the fire mapping). Only
// with the game's window in front, and only while the pointer moves (a controller put down leaves the desktop's mouse alone).
void MenuPointer(IDXGISwapChain* swap) {
    if (togetherpolicy::Current() != togetherpolicy::Mode::kTogether || config::Get().mode != config::Mode::Theater || !g_session ||
        !g_scWidth || !g_scHeight)
        return;
    // Which gate holds the pointer, said as it changes (#112: the headset's log names why it seemed dead after a switch).
    static const char* s_held = nullptr;
    const auto say = [](const char* held) {
        if (held == s_held)
            return;
        s_held = held;
        Log("Menu pointer: %s", held ? held : "moves the cursor again");
    };
    XrPosef aim;
    if (!input::AimPose(aim)) {
        say(menupointer::Held(false, true, true, true));
        return;
    }
    DXGI_SWAP_CHAIN_DESC desc{};
    if (FAILED(swap->GetDesc(&desc)) || !desc.OutputWindow)
        return;
    g_outputWindow = desc.OutputWindow;
    if (GetForegroundWindow() != desc.OutputWindow) {
        say(menupointer::Held(true, false, true, true));
        return;
    }
    const config::Settings& s = config::Get();
    menupointer::V from{aim.position.x, aim.position.y, aim.position.z};
    menupointer::Qn turn{aim.orientation.x, aim.orientation.y, aim.orientation.z, aim.orientation.w};
    float distance = s.screenDistance;
    if (g_theaterPlaced) {  // (the screen where BuildTheater draws it: in front of the head as the flat view came up, #93)
        const XrPosef& sp = g_theaterPose;
        menupointer::InScreen({sp.position.x, sp.position.y, sp.position.z}, {sp.orientation.x, sp.orientation.y, sp.orientation.z, sp.orientation.w}, from,
                              turn);
        distance = 0.0f;
    }
    const menupointer::Spot spot = menupointer::Aim(from, turn, distance, s.screenWidth, s.screenWidth * g_scHeight / g_scWidth);
    static menupointer::Stillness still;
    static ULONGLONG last = 0;
    const ULONGLONG now = GetTickCount64();
    const double dt = last ? (now - last) / 1000.0 : 0.0;
    last = now;
    if (!menupointer::Moving(still, spot, dt)) {
        if (!spot.on)  // (the hand held still is ordinary, every rest of it: not said)
            say(menupointer::Held(true, true, false, false));
        return;
    }
    say(nullptr);
    RECT client{};
    GetClientRect(desc.OutputWindow, &client);
    POINT at{static_cast<LONG>(spot.u * (client.right - 1)), static_cast<LONG>(spot.v * (client.bottom - 1))};
    ClientToScreen(desc.OutputWindow, &at);
    SetCursorPos(at.x, at.y);
    static bool said = false;
    if (!said) {
        said = true;
        Log("Menu pointer: the right controller points the game's cursor on the flat screen (together mode); its trigger clicks");
    }
}

void SetFilmScreen(bool on, float distance, float width, bool hint) {
    g_filmHint.store(hint, std::memory_order_relaxed);
    distance = distance > 0.0f ? std::clamp(distance, filmwatch::kLeast, filmwatch::kMostDistance) : filmwatch::kDistance;
    width = width > 0.0f ? std::clamp(width, filmwatch::kLeast, filmwatch::kMostWidth) : filmwatch::kWidth;
    const bool was = g_filmScreen.exchange(on);
    const float wasDistance = g_filmDistance.exchange(distance), wasWidth = g_filmWidth.exchange(width);
    if (was != on || (on && (wasDistance != distance || wasWidth != width)))
        Log("Film: %s", on ? "the game's films on a screen in the room for the headset (weapon.txt filmscreen 1), and in the window"
                           : "the game's films go to the headset as the window has them, the two eyes' halves (filmscreen 0, or no line)");
    if (on && (was != on || wasDistance != distance || wasWidth != width))
        Log("Film: the screen %.1f m away and %.1f m across, %.0f degrees wide from there", distance, width, filmwatch::WidthDegrees(distance, width));
}

void SetLoadEye(bool on) {
    if (g_loadEye.exchange(on) != on)
        Log("Loading screen: %s", on ? "the game's loading screens go whole to both eyes, and to the window (weapon.txt loadeye 1)"
                                     : "the game's loading screens go to the headset as the window has them, each eye its half (loadeye 0, or no line)");
}

void OnPresent(IDXGISwapChain* swap) {
    gputime::Stamp(gputime::kHudEnd);
    overlay::FinishFrame(swap);  // the HUD's done: the enemies' orange markers come off it
    tutorialrun::Present(swap);  // the VR tips and NO AMMO (tutorial.h)
    g_cardsWait = cabinrun::g_drawn.exchange(false, std::memory_order_relaxed);
    if (!g_cardsWait)  // (the tank's inside was over the last picture: over this one's too, then, and they come after it, BuildStereo)
        cardrun::Present(swap);      // the pictures of his own controller (cardshow.h)
    gripicon::Present(swap);     // the mod's own prompts over it (gripicon.h)
    gputime::Stamp(gputime::kKeyDone);
    overlay::NewFrame();         // the next frame's eye pictures follow
    // Hotkeys and the camera tools work without a headset.
    PollHotkeys();
    togetherdraw::Bench();  // (weapon.txt "drawtest": the bench's made-up draw, #35)
    input::Bench();         // (weapon.txt "mpkeys": the bench's made-up scoreboard, spot, quick knife and knife key, #41)
    // weapon.txt "benchhands 1" (the bench: no headset session, nobody in it): the frame loop's hands step (BuildStereo's) run from here with a made-up head,
    // 1.6 m up, level, looking ahead (the room's -z), so "standin 1"'s right hand holds the gun and the hands' draws are placed as with somebody in the headset.
    // Never while a session runs: its own frame loop does this then.
    static bool s_benchHandsRan = false;
    if (!g_running && skin::BenchHands()) {
        XrPosef head{};
        // ("benchlook N": N degrees down, a turn about the room's x: -z toward -y.)
        const float half = -0.5f * skin::BenchLook() * 3.14159265f / 180.0f;
        head.orientation = {std::sin(half), 0.0f, 0.0f, std::cos(half)};
        head.position = {0.0f, 1.6f, 0.0f};
        input::SyncAlone();
        input::StandIn(head);
        camera::SetHandsPose(0);
        hands::Update(head);
        input::NoteHead(head);  // (the next Sync's spot and quick knife, #41)
        static ULONGLONG s_said = 0;
        if (const ULONGLONG now = GetTickCount64(); now - s_said >= 5000) {
            s_said = now;
            Log("Bench hands: the hands' step run with the made-up head (stand-in %s)", input::StandingIn() ? "holding" : "not holding: weapon.txt standin 1");
        }
        s_benchHandsRan = true;
    } else if (g_running) {
        s_benchHandsRan = false;  // (the session's own frame loop places the hands now)
    } else if (s_benchHandsRan) {
        // The line taken away: the last step's hands would stay drawn where they were (nothing else feeds or clears them without a session).
        s_benchHandsRan = false;
        skin::SetHands(nullptr);
        Log("Bench hands: stopped, the hands let go of (the game's own arms and gun)");
    }
    MenuPointer(swap);
    DrawFocusBands(swap);
    // The cursor's crosshair on the flat screen (issue #8), into the back buffer before the headset's copy and the game's Present.
    if (togetherpolicy::Current() == togetherpolicy::Mode::kTogether && config::Get().mode == config::Mode::Theater) {
        DXGI_SWAP_CHAIN_DESC sd{};
        ID3D11Texture2D* buffer = nullptr;
        if (SUCCEEDED(swap->GetDesc(&sd)) && sd.OutputWindow && SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(&buffer)))) {
            g_outputWindow = sd.OutputWindow;
            // (the device from the buffer, never into g_device: other code reads g_device as "a VR session is up", and setting it
            // without one started the scope view's renderer and stalled the game, 2026-12-01)
            ID3D11Device* device = nullptr;
            buffer->GetDevice(&device);
            D3D11_TEXTURE2D_DESC bd{};
            buffer->GetDesc(&bd);
            if (device) {
                vrsettings::Draw(buffer, bd, device, sd.OutputWindow);  // (the in-VR settings panel, #26: under the crosshair)
                DrawCursor(buffer, bd, device);
                device->Release();
            }
            buffer->Release();
        }
    }
    // The ammo counter on the right wrist (#22): into both eyes' halves before the headset's copy (RenderFrame), the frame's views as built.
    wristdraw::Present(swap);
    {
        // Per-eye views: two views from BF3, in a window twice as wide (each eye a square half).
        bool perEye = config::Get().mode == config::Mode::Stereo && g_stereoTest == kTestViews;
        // (The jet's targeting pod on its screen: one view of the game's while the player sits there, the window as it is: podrun.h.)
        podrun::Step(perEye, g_running && !g_failed && g_scWidth && g_swapchains[kTheater].handle, god::PlayerClientSoldier() != 0, static_cast<int>(g_scWidth),
                     static_cast<int>(g_scHeight));
        views::SetOne(podrun::OneView());
        views::Update(perEye);
        markers::Update();  // the HUD's world markers and heading: hooked only when weapon.txt asks (markers.h)
        window::SetWide(perEye);
        // The window fitted to the monitor in the shape of the picture it shows: the stream view's while it's drawn
        // (on, and the headset's frame loop running, which draws it; or no session running, when one eye is drawn all
        // the same: DrawNoHeadset); else both eyes side by side, 2:1 (the review: without SteamVR, the 2:1 picture was
        // squeezed into a 16:9 window).
        const bool streamDrawn = perEye && streamview::On() && g_running && !g_failed && g_scWidth;
        if (perEye && podrun::Busy() && !(g_running && !g_failed))
            window::SetShape(streamview::Aspect());  // (a session gone while the pod's one view is on its way back to two: the shape it has with two)
        else
            window::SetShape(streamDrawn || PerEyeNoSession() ? streamview::Aspect() : 0.0f);
        // The game's own fullscreen leaves its window to it (window.cpp); looked at twice a second.
        static int s_fullscreenCheck = 0;
        if (++s_fullscreenCheck >= 36) {
            s_fullscreenCheck = 0;
            BOOL fullscreen = FALSE;
            if (SUCCEEDED(swap->GetFullscreenState(&fullscreen, nullptr)))
                window::SetGameFullscreen(fullscreen != FALSE, swap);
        }
    }
    // Together mode's flat screen shows the game's menus: drawn 16:9, whole (issue #12; weapon.txt "menuwide 0": square as before).
    window::SetMenuShape(togetherpolicy::Current() == togetherpolicy::Mode::kTogether && config::Get().mode == config::Mode::Theater &&
                         skin::MenuWide());
    window::Maintain();
    rimshift::Step();  // (the game's dark rim about straight ahead: its shaders made ready for each eye)
    lensround::Step();  // (the dirt on the glass likewise)
    fov::Apply();
    god::Apply();
    bodies::Apply();
    pad::LogRumble();  // (the game's rumble said once a second, headset or not: the bench sees it)
    pad::KeepGlobalInput();  // (the game's pad read with its window in the background: the stick walks behind another window; a look a second)
    levelfix::OnFrame();  // (Swordbreaker's laundry door: weapon.txt "levelfixes", on with no line; before pickups, whose hook it rides)
    stabkillrun::OnFrame();  // (the knife's stab that kills: weapon.txt "knifestab"; the same hook)
    // The game's dropped guns (pickups.h), every frame, headset or not: a swap is told to ammo before ammo meets the new gun.
    pickups::OnFrame();
    ammo::Update();
    gunmechrun::Frame();  // gunmech's rules following the gun in hand (#72): logs only
    hudgame::OnPresent();  // (weapon.txt "hudplace 1" alone: the rounds the HUD shows, the world's names and markers read; without it nothing)
    input::UpdateM320();
    charges::OnFrame();   // (claymores and C4 by hand: weapon.txt "heldclaymore", "heldc4"; nothing with both off)
    grenades::OnFrame();  // (grenades by hand, headset or not: grenades.txt, the game's throw under way and its data put back, the probe)
    // (The mounted gun's seat, headset or not: whether the player sits in a vehicle's seat he controls, which the stance reader next and the look's search
    // read by weapon.txt "seatfix" (the Humvee's seat by default), and the one state the gun seat's gates read, a gun's only with weapon.txt "mountgun 1": mountseat.h.)
    mountseat::Frame();
    input::WatchPose();  // (the soldier's pose from the game, headset or not: the stick's stance acts on it, and the stance for the floor below)
    footsteps::OnFrame();
    remotepose::OnFrame();  // (together mode: others' VR arms kept through the animation's simulation frames, #66)
    vanknock::OnFrame();  // (weapon.txt "vanknock 1" alone: Swordbreaker's van knock-back over both cars' outline; without it nothing)
    fpbatch::OnFrame();  // (weapon.txt "fpbatchlog 1" alone: the first-person batches probe; without it nothing)
    // The game's own ground for things let go of (ground.h): its eye and stance for the feet and the probe, and on foot (no cutscene's or ride's scripted camera)
    // in his body's own pose (the floor the soldier stands on kept where the rays see none, stood.h), then its frame (hooks once asked, the probe, the log).
    // (A seat: mountseat::Seated is false unless weapon.txt "mountgun 1" makes it a gun's (mountseat.h); what keeps a gunner seat's eye out is BodyPose's
    // -1, the pose not read where the player's +0x3D8 is the vehicle (input.cpp: its type check, or mountseat::InVehicle by seatfix; the truck's,
    // 2026-11-26 03:30:48), and the scripted camera of its climb-in.)
    if (float eye[3]; skin::GameEyeWorld(eye))
        ground::SetEye(eye, input::StanceIndex(), !input::InCutscene() && !mountseat::Seated(), input::BodyPose());
    ground::OnFrame();
    laserdot::OnFrame();  // the laser's dot (laserdot.h): its frame, the ray along the held gun's beam, the hide's arming, the log; nothing while off
    lightmove::OnFrame();  // the held gun's own lights (lightmove.h): the hook made once "lightmove" or "laserdot 1" wants it; nothing while off
    ownglow::OnFrame();  // each eye its own answer to whether a lamp is seen (ownglow.h): its hooks, made once; the picture counted
    pickupshine::OnFrame();  // the shine on a gun to pick up in both eyes at once (pickupshine.h): its hook, made once
    skin::Update();
    casings::Update();  // (weapon.txt "casings 2", casings.h)
    skin::Probe(swap);
    skin::LearnFrame(swap);  // (guns never seen, weapon.txt "learnguns": nothing while it's off)
    camera::Probe();
    aim::Probe();

    // (A film's screen holds the overlay's draws over it only for a frame whose film step says so: RenderFrame's FilmStep, below; with no frame
    // worked, the game's draws as before.)
    overlay::SetFilm(false);
    overlay::SetSoldier(god::PlayerClientSoldier() != 0);
    LoadStep(swap);  // (weapon.txt "loadeye 1": whether this frame is a loading screen, told before it goes to the headset or the window)
    const bool hold = RelinkStep();  // (a lost session taken down and tried for again: weapon.txt "relink 1")
    NoVrStep(swap);                  // (the box on the monitor: weapon.txt "novrbox 1")
    if (hold || g_failed || !TryInit(swap)) {
        input::LetGo(SessionLost());  // (lost for good, by its event or a call's result: nothing kept down; otherwise none made yet)
        DrawNoHeadset(swap);          // (one eye in the window, never both side by side)
        return;
    }
    PollEvents();
    if (g_running)
        RenderFrame(swap);
    else
        input::LetGo(SessionLost());
    if (!g_running)
        DrawNoHeadset(swap);  // (one eye in the window, never both side by side)
}

void OnResize() {
    g_resizePending = true;
}

}
