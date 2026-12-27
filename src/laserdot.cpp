#include "laserdot.h"

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#include "depth3d.h"
#include "effects.h"
#include "ground.h"
#include "input.h"
#include "laserdotdraw.h"
#include "laserdotmath.h"
#include "laserrows.h"
#include "lightmoverun.h"
#include "log.h"
#include "overlay.h"
#include "scanthread.h"
#include "scopeview.h"
#include "shaders.h"
#include "skin.h"
#include "togetherpolicy.h"
#include "views.h"

namespace {

constexpr ULONGLONG kSurveyMs = 8000;
constexpr float kReach = 100.0f;        // the ray's length past its start
constexpr uint32_t kFlags = 0x85;       // the knife's 0x95 with ragdolls kept (survey 2 has the two by turns)
constexpr uint32_t kKnifeFlags = 0x95;
constexpr unsigned kUploadMost = 2048;  // the constant buffers noted (H2's own size; for survey 3 any up to this)
constexpr int kUploads = 128;
constexpr float kSurveyNear = 0.5f;     // survey 3: a place within this of where the held gun's own light is

// ---- The words ----
std::atomic<int> g_mode{0};
std::atomic<float> g_brightness{laserrows::kDefaultBrightness};
std::atomic<float> g_size{laserrows::kDefaultSize};
std::atomic<int> g_survey{0};
std::atomic<ULONGLONG> g_surveyUntil{0};
std::atomic<bool> g_hideWord{false};
std::atomic<bool> g_h1Live{false};  // H1's intensity written 0 in the game's data now (to be written back)
std::atomic<bool> g_wanted{false};

void UpdateWanted() {
    g_wanted.store(g_mode.load(std::memory_order_relaxed) != 0 || g_survey.load(std::memory_order_relaxed) != 0 || g_h1Live.load(std::memory_order_relaxed),
                   std::memory_order_relaxed);
}

// H2's numbers all known (from survey 3: laserrows.h).
constexpr bool H2Known() {
    return laserrows::kLightPs != 0 && laserrows::kLightCbSlot >= 0 && laserrows::kLightSpace != laserrows::kSpaceUnknown;
}
bool HideReady() {
    return H2Known() || g_h1Live.load(std::memory_order_relaxed) || lightmove::LaserDark();
}

// The game's laser light given no colour (H3) only while the mod's own dot can be drawn, so one of the two is always there: not before the eyes' pictures'
// size is known, and not for a while after a second of beams whose dot came out in neither picture (laserdotmath.h OneDot).
std::mutex g_oneDotMutex;
laserdot::OneDot g_oneDot;
void NoteUndrawn() {
    std::lock_guard lock(g_oneDotMutex);
    g_oneDot.Undrawn();
}
std::atomic<uint32_t> g_saidNoDot{0};
void NoDot(int which) {
    if (!(g_saidNoDot.fetch_or(1u << which, std::memory_order_relaxed) & (1u << which)))
        Log(which ? "Laser dot: the mod's dot came out in neither eye's picture for %d beams: the game's own light left to it for %llu s, then tried again"
                  : "Laser dot: no size of the eyes' pictures yet: no dot of the mod's, the game's own light left to it",
            laserdot::OneDot::kMost, static_cast<unsigned long long>(laserdot::OneDot::kWaitMs / 1000));
}
bool CanDraw() {
    int width = 0, height = 0;
    if (!views::EyeSize(width, height)) {
        NoDot(0);
        return false;
    }
    bool may = false;
    {
        std::lock_guard lock(g_oneDotMutex);
        may = g_oneDot.May(GetTickCount64());
    }
    if (!may) {
        NoDot(1);
        return false;
    }
    return true;
}

// ---- The dot's own frames (OnFrame: one each picture the headset is given) ----
std::atomic<uint32_t> g_frame{1};

// ---- Hook 1: the hide armed by a held laser gun's body colour draw ----
std::atomic<uint32_t> g_armFrame{0};
std::atomic<int> g_armRow{-1};
std::atomic<int> g_watch{0};  // 1: H2 looks at every draw (laserdot 1, armed, its numbers known); 2: survey 3 does
std::mutex g_sayMutex;
bool g_rowSaid[laserrows::kRowCount] = {};
uint32_t g_rowRefusedSaid[laserrows::kRowCount] = {};

// ---- Each eye's counts ----
struct EyeCounts {
    std::atomic<uint32_t> beamFrame{0}, drawnFrame{0};
    std::atomic<uint32_t> beams{0}, dots{0};  // this second: frames with its beam drawn, with its dot drawn
};
EyeCounts g_eyes[2];
std::atomic<uint32_t> g_beamFrameAny{0};
std::atomic<uint32_t> g_beamInHand{0x80000000u};  // the last frame a beam was drawn in a hand (H3)
std::atomic<int> g_lastRow{-1};
std::atomic<uint32_t> g_anchorA{0}, g_anchorB{0}, g_parkLate{0}, g_skipped{0}, g_cutJumps{0};
std::atomic<uint32_t> g_saidGate{0}, g_saidRefusal{0}, g_saidAnchor{0};

// ---- Anchor B: a dot parked for its eye's sky ----
struct Parked {
    std::mutex m;
    laserdot::Park park;
    laserdot::Constants k{};
    std::atomic<bool> have{false};
};
Parked g_parked[2];

// ---- The world line (eye 0's) and the ray's answer ----
struct WorldLine {
    bool have = false;
    float E[3] = {}, D[3] = {0.0f, 0.0f, 1.0f};
    uint32_t frame = 0;
};
std::mutex g_lineMutex;
WorldLine g_worldLine;

enum RayState : int { kRayNone = 0, kRayHit, kRayNothing, kRayLost, kRayOff };
struct Latest {
    int state = kRayNone;
    float point[3] = {}, normal[3] = {0.0f, 1.0f, 0.0f};
    int what = 0, material = -1;
    float micros = 0.0f, distance = 0.0f;
    ULONGLONG askedAt = 0;
    uint32_t frames = 0;
    bool ownPassed = false;
};
std::mutex g_hitMutex;
Latest g_latest;
float g_lastCut = -1.0f;  // (under g_hitMutex: the cut eye 0 drew with last, for the count of jumps)
float g_predicted[2][2] = {};  // (under g_hitMutex: each eye's dot's middle as its last draw put it, pixels of its picture, and when)
uint32_t g_predictedFrame[2] = {};
int g_predictedSize[2] = {};

// The ray on its way (the render thread's alone: OnFrame).
struct Ray {
    uint32_t serial = 0;
    ULONGLONG askedAt = 0;
    uint32_t askedFrame = 0;
    int links = 0;
    float E[3] = {}, D[3] = {}, end[3] = {};
    uint32_t flags = kFlags;
    bool ownPassed = false;
};
Ray g_ray;
int g_raySurveyFlip = 0, g_raySurveyLines = 0;

// ---- Uploads (H2's buffer; survey 3's every small one) ----
struct NotedUpload {
    ID3D11Resource* resource = nullptr;  // (compared only)
    uint32_t frame = 0;
    unsigned size = 0;
    bool scanned = false;
    int matchOffset = -1, matchSpace = 0;
    float matchOff = 0.0f;
    uint8_t bytes[kUploadMost];
};
std::mutex g_uploadMutex;
std::vector<NotedUpload> g_uploads;  // kUploads of them, made at the first
std::unordered_map<ID3D11Resource*, int> g_uploadAt;
int g_uploadNext = 0;

// ---- Where the held gun's own light is (H2, survey 3) ----
// In each space by laserrows::Space; the view's for each eye. Taken once a frame in OnFrame (the game's gun and eye, outside every draw and lock) and
// at hook 1 (the arms' space, from the colour draw's own frame bone); read in the draws. Never held while a skin.cpp function is called.
struct Expect {
    uint32_t frame = 0, armsFrame = 0, viewFrame[2] = {};
    bool have[laserrows::kSpaces] = {};
    float at[laserrows::kSpaces][3] = {};
    float view[2][3] = {};
};
std::mutex g_expectMutex;
Expect g_expect;
float g_eyeView[2][12] = {};  // (under g_expectMutex: each eye's viewToArms as its beam was last drawn)
uint32_t g_eyeViewFrame[2] = {};

// ---- Survey 3 ----
std::mutex g_surveyMutex;
struct SurveyKey {
    uint64_t ps;
    int slot, offset, space;
};
std::vector<SurveyKey> g_surveySaid;
int g_surveyMatches = 0;

// ---- Survey 1 ----
std::atomic<uint32_t> g_mark{0};
std::atomic<uint32_t> g_skyMark[2] = {}, g_skyFrame[2] = {};
std::atomic<ULONGLONG> g_survey1Said[2] = {};

// ---- H1 ----
struct H1Found {
    bool done = false;
    int count = 0, stacks = 0;
    uintptr_t at[4] = {};
    double megabytes = 0.0, mappedMegabytes = 0.0;
};
// The memory the game's Maps hand out (skin.cpp's Map hook, while H1 may look: memory the game maps for the graphics card, uncached on AMD's cards and
// not always marked so on NVIDIA's): whole allocations, never read by H1's scan, never written. Added to, never taken from (an allocation freed and
// made again elsewhere is only left out for nothing).
constexpr int kMappedMost = 128;
std::atomic<uintptr_t> g_mappedLo[kMappedMost] = {}, g_mappedHi[kMappedMost] = {};
std::atomic<int> g_mappedCount{0};
std::atomic<bool> g_mappedFull{false}, g_watchMaps{false};
std::mutex g_mappedMutex;
ULONGLONG g_watchMapsSince = 0;  // (the render thread's: H1Frame; its scan waits 3 s for the frame's Maps to be noted)
bool g_mappedFullSaid = false;

// [lo, hi) meets an allocation a Map handed out.
bool InMapped(uintptr_t lo, uintptr_t hi) {
    const int n = g_mappedCount.load(std::memory_order_acquire);
    for (int i = 0; i < n; ++i)
        if (lo < g_mappedHi[i].load(std::memory_order_relaxed) && hi > g_mappedLo[i].load(std::memory_order_relaxed))
            return true;
    return false;
}
std::atomic<int> g_h1Scans{0};
std::mutex g_h1Mutex;
H1Found g_h1Found;           // (the scan thread's result, under g_h1Mutex)
uintptr_t g_h1At[4] = {};    // (the render thread's: the Intensity floats written 0)
int g_h1Count = 0;
ULONGLONG g_h1LastScan = 0, g_h1Checked = 0;
bool g_h1ScanSaid = false;

// ---- The shaders ----
std::atomic<ID3D11Device*> g_device{nullptr};  // the game's (not held: only made on, from OnFrame)
std::atomic<bool> g_compileStarted{false};
bool g_madeSaid = false, g_makeFailSaid = false;
ULONGLONG g_compileAt = 0;

// ---- Small sums ----
void ComposeRows(const float* a, const float* b, float* out) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + (c == 3 ? a[r * 4 + 3] : 0.0f);
}
void PointOn(const float* m, const float* p, float* out) {
    for (int r = 0; r < 3; ++r)
        out[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
}
float Distance3(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return laserdot::Length3(d);
}

const char* WhatName(int what) {
    static const char* const names[] = {"unknown", "terrain", "static", "group", "moving", "breakable", "water", "trigger", "character", "body"};
    return what >= 0 && what < static_cast<int>(std::size(names)) ? names[what] : "?";
}
const char* RowName(int row) {
    return row >= 0 && row < laserrows::kRowCount ? laserrows::kRows[row].name : "a laser gun";
}
const char* SpaceName(int space) {
    static const char* const names[laserrows::kSpaces] = {"unknown", "the world", "eye-relative", "the arms' space", "the eye's view"};
    return space >= 0 && space < laserrows::kSpaces ? names[space] : "?";
}

void SayGate(int gate) {
    const uint32_t bit = 1u << (gate & 31);
    if (!(g_saidGate.fetch_or(bit, std::memory_order_relaxed) & bit))
        Log("Laser dot: not drawn: %s", laserdot::GateName(gate));
}
void SayRefusal(int why, const char* where) {
    const uint32_t bit = 1u << (why & 31);
    if (!(g_saidRefusal.fetch_or(bit, std::memory_order_relaxed) & bit))
        Log("Laser dot: not drawn %s: %s", where, laserdotdraw::RefusalName(why));
}

// The look of this moment's draws.
laserdot::Look LookNow() {
    laserdot::Look look;
    look.brightness = g_brightness.load(std::memory_order_relaxed);
    look.size = g_size.load(std::memory_order_relaxed);
    look.texture = laserdotdraw::HaveTexture();
    look.stencilBit = laserrows::kFirstPersonStencilBit;
    const depth3d::DepthModel model;
    look.nearPlane = model.nearPlane;
    look.depthScale = model.depthScale;
    look.nearest = model.minDistance;
    return look;
}

void RememberDevice(ID3D11DeviceContext* ctx) {
    if (g_device.load(std::memory_order_relaxed))
        return;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    if (device) {
        g_device.store(device, std::memory_order_relaxed);
        device->Release();  // (the game holds it)
    }
}

// The held gun's own light's place in the world and less the game's eye, once a frame (OnFrame) while H2 or survey 3 looks: from the game's own gun
// body as last drawn (skin::GameGunBody: its frame bone in the world) and the row's light place on it. The skin calls are made here, never under
// g_expectMutex.
void UpdateExpected(uint32_t frame) {
    const int row = g_armRow.load(std::memory_order_relaxed);
    float world[3] = {}, eyeRelative[3] = {};
    bool haveWorld = false, haveEye = false;
    if (float body[12]; row >= 0 && row < laserrows::kRowCount && skin::GameGunBody(body)) {
        PointOn(body, laserrows::kRows[row].light, world);
        haveWorld = laserdot::Finite(world, 3);
        if (float eye[3]; haveWorld && skin::GameEyeWorld(eye) && laserdot::Finite(eye, 3)) {
            for (int i = 0; i < 3; ++i)
                eyeRelative[i] = world[i] - eye[i];
            haveEye = true;
        }
    }
    std::lock_guard lock(g_expectMutex);
    g_expect.frame = frame;
    g_expect.have[laserrows::kSpaceWorld] = haveWorld;
    std::memcpy(g_expect.at[laserrows::kSpaceWorld], world, sizeof(world));
    g_expect.have[laserrows::kSpaceEyeRelative] = haveEye;
    std::memcpy(g_expect.at[laserrows::kSpaceEyeRelative], eyeRelative, sizeof(eyeRelative));
    // The eyes' views of the arms' place (the arms' space from the colour draw this frame or the last; each eye's view from its beam's draw).
    const bool arms = g_expect.have[laserrows::kSpaceArms] && frame - g_expect.armsFrame <= 2;
    for (int e = 0; e < 2; ++e) {
        g_expect.viewFrame[e] = 0;
        if (!arms || frame - g_eyeViewFrame[e] > 2)
            continue;
        const float* m = g_eyeView[e];  // columns right, up, back; the eye's place the fourth
        const float* a = g_expect.at[laserrows::kSpaceArms];
        const float d[3] = {a[0] - m[3], a[1] - m[7], a[2] - m[11]};
        for (int c = 0; c < 3; ++c)
            g_expect.view[e][c] = m[c] * d[0] + m[4 + c] * d[1] + m[8 + c] * d[2];
        g_expect.viewFrame[e] = frame;
    }
}
// This frame's (or the last's) places, for a draw in eye `eye` (-1 not known): the view's is that eye's.
bool ExpectedNow(uint32_t frame, int eye, Expect& out) {
    std::lock_guard lock(g_expectMutex);
    out = g_expect;
    out.have[laserrows::kSpaceArms] = out.have[laserrows::kSpaceArms] && frame - out.armsFrame <= 2;
    out.have[laserrows::kSpaceView] = (eye == 0 || eye == 1) && out.viewFrame[eye] && frame - out.viewFrame[eye] <= 2;
    if (out.have[laserrows::kSpaceView])
        std::memcpy(out.at[laserrows::kSpaceView], out.view[eye], sizeof(out.view[eye]));
    if (!out.frame || frame - out.frame > 1)
        out.have[laserrows::kSpaceWorld] = out.have[laserrows::kSpaceEyeRelative] = false;
    for (int s = 1; s < laserrows::kSpaces; ++s)
        if (out.have[s])
            return true;
    return false;
}

// The bytes noted for a buffer this frame or the last (under g_uploadMutex), or null.
NotedUpload* NotedLocked(ID3D11Resource* resource, uint32_t frame) {
    const auto it = g_uploadAt.find(resource);
    if (it == g_uploadAt.end())
        return nullptr;
    NotedUpload& u = g_uploads[it->second];
    return u.resource == resource && frame - u.frame <= 1 ? &u : nullptr;
}

// The light's pixel shader (H2): its checksum against the learned one, kept per thread for the shaders seen.
bool IsLightPs(ID3D11PixelShader* ps) {
    struct Seen {
        ID3D11PixelShader* ps;
        bool light;
    };
    thread_local Seen t_seen[32] = {};
    const size_t slot = (reinterpret_cast<uintptr_t>(ps) >> 4) & 31;
    if (t_seen[slot].ps == ps)
        return t_seen[slot].light;
    const bool light = shaders::ChecksumOf(ps) == laserrows::kLightPs;
    t_seen[slot] = {ps, light};
    return light;
}

// A texture view against the LaserProjection's description (laserrows.h kLaserTexture).
bool IsLaserTexture(ID3D11ShaderResourceView* view) {
    if (!view || !laserrows::kLaserTexture.width)
        return false;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    if (!resource)
        return false;
    bool same = false;
    D3D11_RESOURCE_DIMENSION dimension = D3D11_RESOURCE_DIMENSION_UNKNOWN;
    resource->GetType(&dimension);
    if (dimension == D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
        D3D11_TEXTURE2D_DESC d;
        static_cast<ID3D11Texture2D*>(resource)->GetDesc(&d);
        same = d.Width == laserrows::kLaserTexture.width && d.Height == laserrows::kLaserTexture.height &&
               static_cast<unsigned>(d.Format) == laserrows::kLaserTexture.format && d.MipLevels == laserrows::kLaserTexture.mips;
    }
    resource->Release();
    return same;
}

// Survey 3: each draw whose bound pixel shader constants, uploaded this frame, hold a place within 0.5 m of the held gun's own light (in the world,
// less the game's eye, in the arms' space or in the eye's view): said once for each shader, slot, offset and space (24 at most).
void SurveyLightDraw(ID3D11DeviceContext* ctx, const char* drawName, UINT count, uint32_t frame) {
    const int eye = overlay::EyePicturesSoFar();
    Expect expect;
    if (!ExpectedNow(frame, eye, expect))
        return;
    ID3D11Buffer* buffers[D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT] = {};
    ctx->PSGetConstantBuffers(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT, buffers);
    struct Match {
        int slot = -1, offset = -1, space = 0;
        unsigned size = 0;
        float off = 0.0f;
    } match;
    {
        std::lock_guard lock(g_uploadMutex);
        for (int slot = 0; slot < D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT && match.slot < 0; ++slot) {
            NotedUpload* u = buffers[slot] ? NotedLocked(buffers[slot], frame) : nullptr;
            if (!u)
                continue;
            if (!u->scanned) {
                u->scanned = true;
                float best = kSurveyNear;
                const int floats = static_cast<int>(u->size / sizeof(float));
                for (int i = 0; i + 3 <= floats; ++i) {
                    float f[3];
                    std::memcpy(f, u->bytes + i * sizeof(float), sizeof(f));
                    for (int space = laserrows::kSpaceWorld; space < laserrows::kSpaces; ++space) {
                        if (!expect.have[space])
                            continue;
                        const float off = Distance3(f, expect.at[space]);
                        if (off < best) {
                            best = off;
                            u->matchOffset = i * static_cast<int>(sizeof(float));
                            u->matchSpace = space;
                            u->matchOff = off;
                        }
                    }
                }
            }
            if (u->matchOffset >= 0) {
                match.slot = slot, match.offset = u->matchOffset, match.space = u->matchSpace;
                match.size = u->size, match.off = u->matchOff;
            }
        }
    }
    for (ID3D11Buffer*& b : buffers)
        if (b)
            b->Release(), b = nullptr;
    if (match.slot < 0)
        return;
    ID3D11PixelShader* ps = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    ctx->VSGetShader(&vs, nullptr, nullptr);
    const uint64_t psSum = ps ? shaders::ChecksumOf(ps) : 0, vsSum = vs ? shaders::ChecksumOfVs(vs) : 0;
    if (ps)
        ps->Release();
    if (vs)
        vs->Release();
    {
        std::lock_guard lock(g_surveyMutex);
        ++g_surveyMatches;
        for (const SurveyKey& k : g_surveySaid)
            if (k.ps == psSum && k.slot == match.slot && k.offset == match.offset && k.space == match.space)
                return;
        if (g_surveySaid.size() >= 24)
            return;
        g_surveySaid.push_back({psSum, match.slot, match.offset, match.space});
    }
    // Its textures: slot, size, format, mips.
    char textures[640] = "";
    size_t used = 0;
    ID3D11ShaderResourceView* views[16] = {};
    ctx->PSGetShaderResources(0, 16, views);
    for (int i = 0; i < 16; ++i) {
        if (!views[i])
            continue;
        ID3D11Resource* r = nullptr;
        views[i]->GetResource(&r);
        D3D11_RESOURCE_DIMENSION dimension = D3D11_RESOURCE_DIMENSION_UNKNOWN;
        if (r)
            r->GetType(&dimension);
        if (r && dimension == D3D11_RESOURCE_DIMENSION_TEXTURE2D && used + 64 < sizeof(textures)) {
            D3D11_TEXTURE2D_DESC d;
            static_cast<ID3D11Texture2D*>(r)->GetDesc(&d);
            const int n = std::snprintf(textures + used, sizeof(textures) - used, "%st%d %ux%u format %u mips %u", used ? ", " : "", i, d.Width, d.Height,
                                        static_cast<unsigned>(d.Format), d.MipLevels);
            if (n > 0)
                used = std::min(sizeof(textures) - 1, used + static_cast<size_t>(n));
        }
        if (r)
            r->Release();
        views[i]->Release();
    }
    Log("Laser dot: survey 3: %s %u (PS %016llx, VS %016llx): its pixel shader's b%d (%u bytes) holds the held gun's light's place at +%d in %s, "
        "%.3f m off; textures %s; eye %d, frame %u",
        drawName ? drawName : "a draw", count, static_cast<unsigned long long>(psSum), static_cast<unsigned long long>(vsSum), match.slot, match.size,
        match.offset, SpaceName(match.space), match.off, used ? textures : "none", eye, frame);
}

// ---- H1: the first-person light's data in the game's memory ----
bool TailAt(const float* f) {
    for (int k = 0; k < 6; ++k)
        if (std::fabs(f[k] - laserrows::kH1Tail[k]) > 1e-6f)
            return false;
    return true;
}
// An allocation with a guard page in it: a thread's stack (a copy there of the floats is no data of the game's: never written).
bool InStack(uintptr_t address) {
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(reinterpret_cast<LPCVOID>(address), &info, sizeof(info)) != sizeof(info))
        return true;
    const uintptr_t base = reinterpret_cast<uintptr_t>(info.AllocationBase);
    for (uintptr_t at = base; VirtualQuery(reinterpret_cast<LPCVOID>(at), &info, sizeof(info)) == sizeof(info);) {
        if (reinterpret_cast<uintptr_t>(info.AllocationBase) != base)
            break;
        if (info.State == MEM_COMMIT && (info.Protect & PAGE_GUARD))
            return true;
        const uintptr_t next = reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize;
        if (next <= at)
            break;
        at = next;
    }
    return false;
}
// The game's read-write memory looked through for the first-person data (laserrows.h kH1Lead, kH1Tail), on a thread of its own at the lowest priority
// (scanthread.h). Committed PAGE_READWRITE pages alone: never PAGE_GUARD, PAGE_NOCACHE or PAGE_WRITECOMBINE (AMD's cards' mapped memory, read uncached).
DWORD WINAPI FindLightData(LPVOID) {
    ScanThread scanning(g_h1Scans);
    const HANDLE self = GetCurrentProcess();
    std::vector<float> chunk(256 * 1024);
    const SIZE_T chunkBytes = chunk.size() * sizeof(float);
    const auto own = reinterpret_cast<uintptr_t>(chunk.data());
    constexpr size_t kTailFloats = laserrows::kH1TailWithin / sizeof(float);
    constexpr size_t kSpan = 3 + kTailFloats + 6;  // the lead, the gap the tail may be in, the tail
    H1Found found;
    MEMORY_BASIC_INFORMATION info;
    for (uintptr_t at = 0x10000; VirtualQuery(reinterpret_cast<LPCVOID>(at), &info, sizeof(info)) == sizeof(info);) {
        const uintptr_t base = reinterpret_cast<uintptr_t>(info.BaseAddress), end = base + info.RegionSize;
        if (end <= at)
            break;
        const bool mapped = InMapped(base, end);  // (memory a Map handed out: never read)
        if (mapped && info.State == MEM_COMMIT)
            found.mappedMegabytes += static_cast<double>(info.RegionSize) / (1024.0 * 1024.0);
        if (info.State == MEM_COMMIT && info.Protect == PAGE_READWRITE && !mapped) {
            for (uintptr_t from = base; from + 64 <= end;) {
                const SIZE_T want = std::min<SIZE_T>(chunkBytes, end - from);
                SIZE_T got = 0;
                if (!ReadProcessMemory(self, reinterpret_cast<LPCVOID>(from), chunk.data(), want, &got) || got < 64)
                    break;
                found.megabytes += static_cast<double>(got) / (1024.0 * 1024.0);
                const size_t floats = got / sizeof(float);
                for (size_t i = 0; i + 9 <= floats; ++i) {
                    if (chunk[i] != laserrows::kH1Lead[0] || chunk[i + 1] != laserrows::kH1Lead[1] || chunk[i + 2] != laserrows::kH1Lead[2])
                        continue;
                    const uintptr_t place = from + i * sizeof(float);
                    if ((place >= own && place < own + chunkBytes) || InMapped(place, place + kSpan * sizeof(float)))
                        continue;
                    for (size_t k = i + 3; k + 6 <= floats && k - i - 3 <= kTailFloats; ++k) {
                        if (!TailAt(&chunk[k]))
                            continue;
                        const uintptr_t intensity = place + sizeof(float);  // (the lead's second float)
                        bool known = false;
                        for (int n = 0; n < found.count; ++n)
                            known = known || found.at[n] == intensity;
                        if (!known && InStack(intensity))
                            ++found.stacks;
                        else if (!known && found.count < static_cast<int>(std::size(found.at)))
                            found.at[found.count++] = intensity;
                        break;
                    }
                }
                if (got < want || from + got >= end || got <= kSpan * sizeof(float))
                    break;
                from += got - kSpan * sizeof(float);  // (a match across the seam seen whole in the next chunk)
            }
        }
        at = end;
    }
    std::fill(chunk.begin(), chunk.end(), 0.0f);  // (no copy of the floats left in the heap for the next scan to find)
    scanning.Foreground();
    found.done = true;
    std::lock_guard lock(g_h1Mutex);
    g_h1Found = found;
    return 0;
}

// The floats at an Intensity's place as wanted (its intensity `intensity`, the tail after it), on a committed read-write page: read again before every
// write.
bool LightDataThere(uintptr_t intensityAt, float intensity) {
    const uintptr_t from = intensityAt - sizeof(float);
    float f[3 + laserrows::kH1TailWithin / sizeof(float) + 6] = {};
    if (InMapped(from, from + sizeof(f)))
        return false;  // (memory a Map handed out since it was found: never read, never written)
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(reinterpret_cast<LPCVOID>(from), &info, sizeof(info)) != sizeof(info) || info.State != MEM_COMMIT || info.Protect != PAGE_READWRITE)
        return false;
    SIZE_T got = 0;
    bool there = ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(from), f, sizeof(f), &got) && got >= 3 * sizeof(float) &&
                 f[0] == laserrows::kH1Lead[0] && f[1] == intensity && f[2] == laserrows::kH1Lead[2];
    if (there) {
        there = false;
        for (size_t k = 3; (k + 6) * sizeof(float) <= got && !there; ++k)
            there = TailAt(&f[k]);
    }
    SecureZeroMemory(f, sizeof(f));  // (no copy of them left on this stack)
    return there;
}
bool WriteIntensity(uintptr_t at, float value) {
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), &value, sizeof(value), nullptr) != FALSE;
}

// H1, once a frame on the render thread: looked for (once a level: again a minute after nothing's found, or after its data went), written 0 after the
// page and the floats are read again, written back to 100 when not wanted.
void H1Frame(ULONGLONG now) {
    const bool wanted = g_mode.load(std::memory_order_relaxed) == 1 && g_hideWord.load(std::memory_order_relaxed) && !H2Known();
    // The game's Maps noted while H1 may look (skin.cpp's Map hook: one relaxed load a Map otherwise).
    if (g_watchMaps.exchange(wanted, std::memory_order_relaxed) != wanted && wanted)
        g_watchMapsSince = now;
    if (!wanted) {
        if (g_h1Live.load(std::memory_order_relaxed)) {
            for (int n = 0; n < g_h1Count; ++n) {
                if (LightDataThere(g_h1At[n], 0.0f) && WriteIntensity(g_h1At[n], laserrows::kIntensity))
                    Log("Laser dot: H1: restored %.0f at %p", laserrows::kIntensity, reinterpret_cast<void*>(g_h1At[n]));
                else
                    Log("Laser dot: H1: its data at %p isn't as it was written any more: left alone", reinterpret_cast<void*>(g_h1At[n]));
            }
            g_h1Count = 0;
            g_h1Live.store(false, std::memory_order_relaxed);
            UpdateWanted();
        }
        return;
    }
    if (g_h1Live.load(std::memory_order_relaxed)) {
        if (now - g_h1Checked < 1000)
            return;
        g_h1Checked = now;
        for (int n = 0; n < g_h1Count; ++n)
            if (!LightDataThere(g_h1At[n], 0.0f)) {
                Log("Laser dot: H1: its data at %p changed (a load?): forgotten, looked for again", reinterpret_cast<void*>(g_h1At[n]));
                g_h1Count = 0;
                g_h1Live.store(false, std::memory_order_relaxed);
                g_h1LastScan = 0;
                UpdateWanted();
                return;
            }
        return;
    }
    H1Found found;
    {
        std::lock_guard lock(g_h1Mutex);
        found = g_h1Found;
        g_h1Found = H1Found{};
    }
    if (found.done) {
        int written = 0;
        for (int n = 0; n < found.count; ++n) {
            if (!LightDataThere(found.at[n], laserrows::kIntensity)) {
                Log("Laser dot: H1: found at %p, but it isn't there any more (or its page isn't writable): not written", reinterpret_cast<void*>(found.at[n]));
                continue;
            }
            if (WriteIntensity(found.at[n], 0.0f) && LightDataThere(found.at[n], 0.0f)) {
                g_h1At[written++] = found.at[n];
                Log("Laser dot: H1: found at %p (the 9 floats): intensity %.0f -> 0", reinterpret_cast<void*>(found.at[n]), laserrows::kIntensity);
            } else {
                Log("Laser dot: H1: found at %p, page not writable", reinterpret_cast<void*>(found.at[n]));
            }
        }
        if (!found.count)
            Log("Laser dot: H1: not found in %.0f MB of the game's read-write memory%s (%.0f MB its Maps handed out left out)", found.megabytes,
                found.stacks ? " (copies on threads' stacks left out)" : "", found.mappedMegabytes);
        g_h1Count = written;
        if (written) {
            g_h1Checked = now;
            g_h1Live.store(true, std::memory_order_relaxed);
            UpdateWanted();
        }
        return;
    }
    if (g_mappedFull.load(std::memory_order_relaxed)) {
        if (!g_mappedFullSaid) {
            g_mappedFullSaid = true;
            Log("Laser dot: H1: the game's Maps handed out more than %d allocations: its memory isn't looked through (what a Map hands out is never "
                "read); the game's dot stays",
                kMappedMost);
        }
        return;
    }
    if (now - g_watchMapsSince < 3000)
        return;  // (the frame's Maps noted first, so its scan leaves them all out)
    if (g_h1Scans.load(std::memory_order_acquire) == 0 && (!g_h1LastScan || now - g_h1LastScan >= 60000)) {
        g_h1LastScan = now;
        g_h1Scans.fetch_add(1, std::memory_order_acq_rel);
        if (HANDLE thread = CreateThread(nullptr, 0, FindLightData, nullptr, 0, nullptr)) {
            CloseHandle(thread);
            if (!g_h1ScanSaid) {
                g_h1ScanSaid = true;
                Log("Laser dot: H1: the game's memory looked through for the first-person laser light's data (a thread of its own, at the lowest priority)");
            }
        } else {
            g_h1Scans.fetch_sub(1, std::memory_order_acq_rel);
        }
    }
}

// ---- The ray (OnFrame): its answer taken, the next asked ----
void PublishRay(int state, const ground::SweepHit* hit, float distance) {
    Latest l;
    l.state = state;
    l.askedAt = g_ray.askedAt;
    l.frames = g_frame.load(std::memory_order_relaxed) - g_ray.askedFrame;
    l.ownPassed = g_ray.ownPassed;
    l.distance = distance;
    if (hit) {
        std::memcpy(l.point, hit->point, sizeof(l.point));
        std::memcpy(l.normal, hit->normal, sizeof(l.normal));
        l.what = static_cast<int>(hit->what);
        l.material = hit->material;
        l.micros = hit->micros;
    }
    std::lock_guard lock(g_hitMutex);
    g_latest = l;
}

void RayFrame(ULONGLONG now, uint32_t frame) {
    const int survey = g_survey.load(std::memory_order_relaxed);
    if (g_ray.serial) {
        ground::SweepHit hit;
        const int back = ground::SweepBack(g_ray.serial, hit);
        if (back == 1) {
            const int kind = laserdot::Classify(hit.hit, static_cast<int>(hit.what), hit.entity, input::PlayerPhysics());
            const float distance = hit.hit ? Distance3(hit.point, g_ray.E) : 0.0f;  // (from the line's own start, whichever link it came from)
            if (survey == 2 && g_raySurveyLines < 40) {
                ++g_raySurveyLines;
                Log("Laser dot: survey 2: flags %02X from (%.2f %.2f %.2f) along (%.4f %.4f %.4f): %s, %.2f m, %s, material %d, normal (%.2f %.2f %.2f), "
                    "link %d, %u frames, %.0f us",
                    g_ray.flags, g_ray.E[0], g_ray.E[1], g_ray.E[2], g_ray.D[0], g_ray.D[1], g_ray.D[2], hit.hit ? "hit" : "nothing", distance,
                    WhatName(static_cast<int>(hit.what)), hit.material, hit.normal[0], hit.normal[1], hit.normal[2], g_ray.links, frame - g_ray.askedFrame,
                    hit.micros);
            }
            switch (laserdot::ChainNextOf(kind, g_ray.links)) {
            case laserdot::kChainOn: {
                // Through the player's own body or glass: on from 2 cm past it, to the same end.
                float from[3];
                for (int i = 0; i < 3; ++i)
                    from[i] = hit.point[i] + laserdot::kChainStep * g_ray.D[i];
                g_ray.ownPassed = g_ray.ownPassed || static_cast<int>(hit.what) == 8;
                if (const uint32_t serial = ground::Sweep(from, g_ray.end, g_ray.flags)) {
                    g_ray.serial = serial;
                    ++g_ray.links;
                    return;  // (the next link's answer in a frame or two)
                }
                PublishRay(kRayLost, nullptr, 0.0f);
                break;
            }
            case laserdot::kChainKeep:
                PublishRay(kRayHit, &hit, distance);
                break;
            default:
                PublishRay(kRayNothing, &hit, 0.0f);
                break;
            }
            g_ray.serial = 0;
        } else if (back < 0 || now - g_ray.askedAt > static_cast<ULONGLONG>(laserdot::kMaxAgeMs)) {
            PublishRay(kRayLost, nullptr, 0.0f);
            g_ray.serial = 0;
        } else {
            return;  // (still on its way: one at a time)
        }
    }
    // The next, along the line eye 0 drew last, while a beam was drawn in the last 2 frames.
    if (frame - g_beamFrameAny.load(std::memory_order_relaxed) > 2)
        return;
    WorldLine line;
    {
        std::lock_guard lock(g_lineMutex);
        line = g_worldLine;
    }
    if (!line.have || frame - line.frame > 2)
        return;
    float from[3], to[3];
    for (int i = 0; i < 3; ++i) {
        from[i] = line.E[i] + laserdot::kChainStep * line.D[i];
        to[i] = line.E[i] + kReach * line.D[i];
    }
    const uint32_t flags = survey == 2 ? ((g_raySurveyFlip++ & 1) ? kKnifeFlags : kFlags) : kFlags;
    const uint32_t serial = ground::Sweep(from, to, flags);
    if (!serial) {
        PublishRay(kRayOff, nullptr, 0.0f);
        return;
    }
    g_ray = Ray{};
    g_ray.serial = serial;
    g_ray.askedAt = now;
    g_ray.askedFrame = frame;
    g_ray.flags = flags;
    std::memcpy(g_ray.E, line.E, sizeof(g_ray.E));
    std::memcpy(g_ray.D, line.D, sizeof(g_ray.D));
    std::memcpy(g_ray.end, to, sizeof(g_ray.end));
}

// ---- The draw ----
bool DrawInto(int which, ID3D11DeviceContext* ctx, int eye, const laserdot::Constants& k, int* why, laserdotdraw::Seen* seen) {
    int width = 0, height = 0;
    views::EyeSize(width, height);
    laserdotdraw::Target target;
    target.eyeWidth = width, target.eyeHeight = height;
    return laserdotdraw::DrawDot(ctx, eye, k, target, [which, ctx](UINT vertices, UINT first) { effects::DrawOwn(which, ctx, vertices, first); }, why,
                                 seen);
}

void NoteDrawn(int eye, uint32_t frame, bool atSky, const laserdotdraw::Seen& seen) {
    {
        std::lock_guard lock(g_oneDotMutex);
        g_oneDot.Drawn();
    }
    g_eyes[eye].drawnFrame.store(frame, std::memory_order_relaxed);
    g_eyes[eye].dots.fetch_add(1, std::memory_order_relaxed);
    (atSky ? g_anchorB : g_anchorA).fetch_add(1, std::memory_order_relaxed);
    const uint32_t bit = atSky ? 2u : 1u;
    if (g_saidAnchor.fetch_or(bit, std::memory_order_relaxed) & bit)
        return;
    if (atSky)
        Log("Laser dot: drawn at the eye's sky (%ux%u, depth %u read in place%s, stencil bit 0x%02X)", seen.width, seen.height, seen.depthFormat,
            seen.depthFromShader ? " from the sky's own view of it" : "", laserrows::kFirstPersonStencilBit);
    else
        Log("Laser dot: drawn right after the beam in each eye's picture (%ux%u RGBA16F, depth %u read in place, stencil bit 0x%02X)", seen.width,
            seen.height, seen.depthFormat, laserrows::kFirstPersonStencilBit);
}

// Survey 1 at the beam: once a second for each eye.
void SurveyBeam(int which, ID3D11DeviceContext* ctx, const laserdot::Beam& beam, const float* vp, int eye, uint32_t frame, uint32_t mark) {
    const ULONGLONG now = GetTickCount64();
    const int e = eye == 1 ? 1 : 0;
    if (now - g_survey1Said[e].load(std::memory_order_relaxed) < 1000)
        return;
    g_survey1Said[e].store(now, std::memory_order_relaxed);
    char state[768];
    laserdotdraw::Describe(ctx, state, sizeof(state));
    // ViewOfDraw's view-projection against the one this thread uploaded last (+176 of the per-view constants, as the card got it).
    float most = -1.0f;
    ID3D11Resource* resource = nullptr;
    if (const uint8_t* constants = skin::LatestViewConstants(resource); constants && vp) {
        float uploaded[16];
        std::memcpy(uploaded, constants + 176, sizeof(uploaded));
        most = 0.0f;
        for (int i = 0; i < 16; ++i)
            most = std::max(most, std::fabs(uploaded[i] - vp[i]));
    }
    const bool known = eye == 0 || eye == 1;
    const bool skyBefore = known && g_skyFrame[eye].load(std::memory_order_relaxed) == frame;
    Log("Laser dot: survey 1: eye %d, %s context: %s; the beam's draw mark %u, %s (the sky's mark %u); its frame %s; its bone on the gun's frame at "
        "(%.4f %.4f %.4f) along (%.4f %.4f %.4f); ViewOfDraw's view-projection %s",
        eye, which ? "a deferred" : "the immediate", state, mark, skyBefore ? "after the eye's sky this frame" : "before the eye's sky this frame (or none seen)",
        known ? g_skyMark[eye].load(std::memory_order_relaxed) : 0u, beam.exact ? "exact (this view's)" : "from another view", beam.start[0], beam.start[1],
        beam.start[2], beam.along[0], beam.along[1], beam.along[2],
        !vp ? "not known" : most < 0.0f ? "known (no upload on this thread to compare)" : most < 1e-4f ? "the uploaded +176's (to 1e-4)" : "OFF the uploaded +176's");
    if (most >= 1e-4f)
        Log("Laser dot: survey 1: the largest difference from the uploaded +176's: %.5f", most);
}

}  // namespace

namespace laserdot {

void SetMode(int mode, float brightness, float size) {
    mode = std::clamp(mode, 0, 2);
    if (!std::isfinite(brightness) || brightness <= 0.0f)
        brightness = laserrows::kDefaultBrightness;
    if (!std::isfinite(size) || size <= 0.0f)
        size = laserrows::kDefaultSize;
    brightness = std::clamp(brightness, 0.5f, 2000.0f);
    size = std::clamp(size, 0.1f, 10.0f);
    const int was = g_mode.exchange(mode, std::memory_order_relaxed);
    const float wasBright = g_brightness.exchange(brightness, std::memory_order_relaxed), wasSize = g_size.exchange(size, std::memory_order_relaxed);
    UpdateWanted();
    if (was == mode && wasBright == brightness && wasSize == size)
        return;
    if (was != mode) {
        g_saidGate.store(0, std::memory_order_relaxed);  // (each said again for the new mode)
        g_saidRefusal.store(0, std::memory_order_relaxed);
    }
    g_saidNoDot.store(0, std::memory_order_relaxed);
    {
        std::lock_guard lock(g_oneDotMutex);
        g_oneDot = laserdot::OneDot{};
    }
    if (mode == 1 && H2Known())
        Log("Laser dot: on: the mod's dot on each held laser gun's beam (brightness %.0f, size %.2f); the game's dot hidden by skipping its light's draw (H2)",
            brightness, size);
    else if (mode == 1 && g_hideWord.load(std::memory_order_relaxed))
        Log("Laser dot: on: the mod's dot on each held laser gun's beam (brightness %.0f, size %.2f) once the game's dot is switched off in its data (H1, "
            "laserdothide 1); till then not drawn",
            brightness, size);
    else if (mode == 1)
        Log("Laser dot: on: the mod's dot on each held laser gun's beam (brightness %.0f, size %.2f) while the game's own laser light is given no colour (H3)", brightness, size);
    else if (mode == 2)
        Log("Laser dot: test: both dots shown (laserdot 2: brightness %.0f, size %.2f)", brightness, size);
    else
        Log("Laser dot: off: the game's dot as the game draws it");
}

void SetSurvey(int survey) {
    survey = std::clamp(survey, 0, 3);
    if (!survey) {
        if (const int was = g_survey.exchange(0, std::memory_order_relaxed))
            Log("Laser dot: survey %d stopped", was);
        UpdateWanted();
        return;
    }
    {
        std::lock_guard lock(g_surveyMutex);
        g_surveySaid.clear();
        g_surveyMatches = 0;
    }
    g_survey1Said[0].store(0, std::memory_order_relaxed);
    g_survey1Said[1].store(0, std::memory_order_relaxed);
    g_surveyUntil.store(GetTickCount64() + kSurveyMs, std::memory_order_relaxed);
    g_survey.store(survey, std::memory_order_relaxed);
    UpdateWanted();
    static const char* const what[] = {"", "the beam's draw, once a second in each eye", "the ray, flags 85 and 95 by turns",
                                       "the draws whose constants hold the held gun's own light's place"};
    Log("Laser dot: survey %d for %llu s: %s", survey, static_cast<unsigned long long>(kSurveyMs / 1000), what[survey]);
}

void SetHide(bool on) {
    if (g_hideWord.exchange(on, std::memory_order_relaxed) != on)
        Log("Laser dot: H1 %s", on ? "asked (laserdothide 1): with laserdot 1, the game's dot's intensity written 0 in its data once found"
                                   : "off: the game's dot's data left as the game has it (written back first if it was changed)");
}

bool Wanted() {
    return g_wanted.load(std::memory_order_relaxed);
}

bool WatchingMaps() {
    return g_watchMaps.load(std::memory_order_relaxed);
}

void NoteMap(const void* data) {
    const auto at = reinterpret_cast<uintptr_t>(data);
    if (!at || InMapped(at, at + 1))
        return;  // (nearly every Map: an allocation noted already)
    MEMORY_BASIC_INFORMATION info;
    if (VirtualQuery(data, &info, sizeof(info)) != sizeof(info) || info.State != MEM_COMMIT || !info.AllocationBase)
        return;
    // The whole allocation it's in: from its base to the end of its last region.
    const uintptr_t lo = reinterpret_cast<uintptr_t>(info.AllocationBase);
    uintptr_t hi = reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize;
    for (int regions = 0; regions < 4096; ++regions) {
        MEMORY_BASIC_INFORMATION next;
        if (VirtualQuery(reinterpret_cast<LPCVOID>(hi), &next, sizeof(next)) != sizeof(next) || next.AllocationBase != info.AllocationBase ||
            !next.RegionSize)
            break;
        hi = reinterpret_cast<uintptr_t>(next.BaseAddress) + next.RegionSize;
    }
    std::lock_guard lock(g_mappedMutex);
    if (InMapped(at, at + 1))
        return;
    const int n = g_mappedCount.load(std::memory_order_relaxed);
    if (n >= kMappedMost) {
        g_mappedFull.store(true, std::memory_order_relaxed);  // (H1 then never looks: what it can't leave out it never reads)
        return;
    }
    g_mappedLo[n].store(lo, std::memory_order_relaxed);
    g_mappedHi[n].store(hi, std::memory_order_relaxed);
    g_mappedCount.store(n + 1, std::memory_order_release);
}

void NoteHeldDraw(const HeldNote& note, const float* inverse, const float* game, Beam& beam) {
    beam = Beam{};
    const laserrows::LaserRow* row = laserrows::RowOf(note.kind);
    if (!row)
        return;
    const int rowIndex = laserrows::IndexOf(row);
    const uint32_t frame = g_frame.load(std::memory_order_relaxed);
    if (note.colour && note.inHand) {
        g_armFrame.store(frame, std::memory_order_relaxed);
        g_armRow.store(rowIndex, std::memory_order_relaxed);
        if (H2Known() && g_mode.load(std::memory_order_relaxed) == 1)
            g_watch.fetch_or(1, std::memory_order_relaxed);
        // The game's own light's place in the arms' space, from this draw's frame bone (H2, survey 3): only while they look.
        double frameBone[12];
        if (g_watch.load(std::memory_order_relaxed) && inverse && InvertPlacing(inverse, frameBone)) {
            float frameRows[12], arms[3];
            for (int i = 0; i < 12; ++i)
                frameRows[i] = static_cast<float>(frameBone[i]);
            PointOn(frameRows, row->light, arms);
            if (Finite(arms, 3)) {
                std::lock_guard lock(g_expectMutex);
                std::memcpy(g_expect.at[laserrows::kSpaceArms], arms, sizeof(arms));
                g_expect.have[laserrows::kSpaceArms] = true;
                g_expect.armsFrame = frame;
            }
        }
    }
    if (!IsBeamKey(note.count, note.start) || !inverse || !game)
        return;
    float rel0[12];
    ComposeRows(inverse, game, rel0);
    const BeamCheck c = IsBeam(note.count, note.start, note.kind, note.sightOwn, rel0,
                               laserrows::kEmitterMeasured[rowIndex] ? laserrows::kMeasuredEmitter[rowIndex] : nullptr);
    {
        std::lock_guard lock(g_sayMutex);
        if (c.verdict == kBeam && !g_rowSaid[rowIndex]) {
            g_rowSaid[rowIndex] = true;
            Log("Laser dot: %s (%u): its beam is draw 12/0, from (%.4f %.4f %.4f) on its frame along (%.4f %.4f %.4f), %.1f mm off the table's emitter%s",
                row->name, note.kind, rel0[3], rel0[7], rel0[11], rel0[2], rel0[6], rel0[10], c.offTable * 1000.0f,
                c.offMeasured >= 0.0f ? " (within 3 cm of its measured one)" : "");
        } else if (c.verdict != kBeam && c.verdict >= 0 && c.verdict < 32 && !(g_rowRefusedSaid[rowIndex] & (1u << c.verdict))) {
            g_rowRefusedSaid[rowIndex] |= 1u << c.verdict;
            Log("Laser dot: draw 12/0 on the %s isn't its beam (%s: its start %.1f cm ahead, %.1f cm off its axis, %.1f degrees off its z, %.1f cm off the "
                "table's emitter): no dot",
                row->name, VerdictName(c.verdict), c.ahead * 100.0f, c.offAxis * 100.0f, c.degreesOff, c.offTable * 100.0f);
        }
    }
    if (c.verdict != kBeam)
        return;
    beam.isBeam = true;
    beam.kind = note.kind;
    beam.inHand = note.inHand;
    beam.exact = note.exact;
    beam.frame = frame;
    beam.start[0] = rel0[3], beam.start[1] = rel0[7], beam.start[2] = rel0[11];
    beam.along[0] = rel0[2], beam.along[1] = rel0[6], beam.along[2] = rel0[10];
    g_lastRow.store(rowIndex, std::memory_order_relaxed);
}

void AfterBeam(int which, ID3D11DeviceContext* ctx, const Beam& beam, const float* bones, const float* fromWorld, const float* origin, bool have,
               const float* vp, int eye, const float* viewToArms) {
    if (!beam.isBeam || !ctx || !bones)
        return;
    RememberDevice(ctx);
    const uint32_t frame = g_frame.load(std::memory_order_relaxed);
    const int mode = g_mode.load(std::memory_order_relaxed);
    const int survey = g_survey.load(std::memory_order_relaxed);
    const uint32_t mark = g_mark.fetch_add(1, std::memory_order_relaxed) + 1;
    if (survey == 1)
        SurveyBeam(which, ctx, beam, vp, eye, frame, mark);
    if ((eye == 0 || eye == 1) && viewToArms && g_watch.load(std::memory_order_relaxed)) {
        std::lock_guard lock(g_expectMutex);
        std::memcpy(g_eyeView[eye], viewToArms, sizeof(g_eyeView[eye]));
        g_eyeViewFrame[eye] = frame;
    }
    Line line;
    if (!LineFromBone(bones, line)) {
        if (mode)
            SayGate(kGateNoBeam);
        return;
    }
    // This frame's world line, from eye 0's draw: the ray goes along it (OnFrame).
    if (eye == 0 && fromWorld && origin) {
        WorldLine w;
        if (DrawnToWorld(fromWorld, origin, have, line.E, line.D, w.E, w.D) && Finite(w.E, 3)) {
            w.have = true;
            w.frame = frame;
            std::lock_guard lock(g_lineMutex);
            g_worldLine = w;
        }
    }
    if ((eye == 0 || eye == 1) && g_eyes[eye].beamFrame.exchange(frame, std::memory_order_relaxed) != frame)
        g_eyes[eye].beams.fetch_add(1, std::memory_order_relaxed);
    g_beamFrameAny.store(frame, std::memory_order_relaxed);
    if (beam.inHand) {
        g_beamInHand.store(frame, std::memory_order_relaxed);
        std::lock_guard lock(g_oneDotMutex);
        g_oneDot.Beam(GetTickCount64());
    }
    GateInputs gi;
    gi.mode = mode;
    gi.hideReady = HideReady();
    gi.beam = true;
    gi.inHand = beam.inHand;
    gi.view = vp != nullptr && viewToArms != nullptr;
    gi.eye = eye;
    gi.scope = scopeview::Drawing();
    gi.drawnAlready = (eye == 0 || eye == 1) && g_eyes[eye].drawnFrame.load(std::memory_order_relaxed) == frame;
    const int gate = GateOf(gi);
    if (gate != kGateDraw) {
        if (gate == kGateHideNotReady || gate == kGateNoView || gate == kGateNoEye || gate == kGateScope || gate == kGateLying)
            SayGate(gate);
        if (mode == 1 && (gate == kGateNoView || gate == kGateNoEye))  // (past the hide's gate: the game's light is dark now, and no dot of the mod's)
            NoteUndrawn();
        return;
    }
    // Where the light stops: the ray's latest hit brought into this draw's space, crossed with this frame's line.
    const Look look = LookNow();
    const float tanHalf = laserrows::kTanHalf * look.size;
    Cut cut;
    if (fromWorld && origin) {
        std::lock_guard lock(g_hitMutex);
        if (g_latest.state == kRayHit) {
            float hit[3], normal[3];
            WorldToDrawn(fromWorld, origin, have, g_latest.point, g_latest.normal, hit, normal);
            cut = CutFromHit(line, hit, normal, static_cast<float>(GetTickCount64() - g_latest.askedAt), tanHalf);
        }
        if (eye == 0) {
            const float now = cut.have ? cut.cut : -1.0f;
            if (g_lastCut >= 0.0f && now >= 0.0f && std::fabs(now - g_lastCut) > 0.5f * std::max(g_lastCut, 0.5f))
                g_cutJumps.fetch_add(1, std::memory_order_relaxed);
            g_lastCut = now;
        }
    }
    int width = 0, height = 0;
    views::EyeSize(width, height);
    Constants k;
    if (!MakeConstants(vp, viewToArms, line, cut.tFar, static_cast<float>(width), static_cast<float>(height), 0.0f, 0.0f, look, k)) {
        if (!ViewFit(vp, viewToArms))
            NoteUndrawn();
        return;  // (else none of its strip in the picture: the beam points away, and no dot is right; or no eye size yet: CanDraw)
    }
    // Where its middle should be in this eye's picture (the line at the cut), for tools\laserdotpics.ps1: in the once-a-second line.
    if (cut.have) {
        const float P[3] = {line.E[0] + cut.cut * line.D[0], line.E[1] + cut.cut * line.D[1], line.E[2] + cut.cut * line.D[2]};
        float px[2];
        if (ToPixel(vp, static_cast<float>(width), static_cast<float>(height), P, px)) {
            std::lock_guard lock(g_hitMutex);
            g_predicted[eye][0] = px[0], g_predicted[eye][1] = px[1];
            g_predictedFrame[eye] = frame;
            g_predictedSize[0] = width, g_predictedSize[1] = height;
        }
    }
    NoteUndrawn();  // (NoteDrawn takes it back)
    int why = -1;
    laserdotdraw::Seen seen;
    if (DrawInto(which, ctx, eye, k, &why, &seen)) {
        NoteDrawn(eye, frame, false, seen);
        // (One dot an eye a frame: one parked for this eye's sky from an earlier draw of the beam this frame isn't drawn too.)
        if (g_parked[eye].have.load(std::memory_order_relaxed)) {
            std::lock_guard lock(g_parked[eye].m);
            g_parked[eye].park = Park{};
            g_parked[eye].have.store(false, std::memory_order_relaxed);
        }
        return;
    }
    if (why == laserdotdraw::kNotEyesPicture) {
        // Into another picture than the eye's (the G-buffer: the beam drawn before the lighting): parked for this eye's sky in this frame.
        {
            std::lock_guard lock(g_parked[eye].m);
            g_parked[eye].park = Park{true, eye, frame};
            g_parked[eye].k = k;
            g_parked[eye].have.store(true, std::memory_order_relaxed);
        }
        if (!(g_saidAnchor.fetch_or(4u, std::memory_order_relaxed) & 4u))
            Log("Laser dot: the beam is drawn before the lighting (%u targets, the first format %u, %ux%u): its dot drawn at the eye's sky", seen.rtvCount,
                seen.rtvFormat, seen.width, seen.height);
        return;
    }
    SayRefusal(why, "at the beam");
}

void BeforeSky(int which, ID3D11DeviceContext* ctx, UINT count) {
    if (count != 6 || !ctx)
        return;
    const bool parked = g_parked[0].have.load(std::memory_order_relaxed) || g_parked[1].have.load(std::memory_order_relaxed);
    const bool survey = g_survey.load(std::memory_order_relaxed) == 1;
    if ((!parked && !survey) || scopeview::Drawing())
        return;
    ID3D11PixelShader* ps = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    if (!ps)
        return;
    ps->Release();  // (only compared: the game holds it)
    if (!shaders::IsSky(ps))
        return;
    const int eye = overlay::EyePicturesSoFar();
    if (eye != 0 && eye != 1)
        return;
    const uint32_t frame = g_frame.load(std::memory_order_relaxed);
    if (survey) {
        g_skyMark[eye].store(g_mark.fetch_add(1, std::memory_order_relaxed) + 1, std::memory_order_relaxed);
        g_skyFrame[eye].store(frame, std::memory_order_relaxed);
    }
    if (!g_parked[eye].have.load(std::memory_order_relaxed))
        return;
    Constants k;
    bool due = false;
    {
        std::lock_guard lock(g_parked[eye].m);
        Park& p = g_parked[eye].park;
        if (p.have) {
            due = ParkDue(p, eye, frame);
            if (due)
                k = g_parked[eye].k;
            else
                g_parkLate.fetch_add(1, std::memory_order_relaxed);  // (another frame's: never drawn)
            p = Park{};
        }
        g_parked[eye].have.store(false, std::memory_order_relaxed);
    }
    if (!due || g_eyes[eye].drawnFrame.load(std::memory_order_relaxed) == frame)
        return;  // (another frame's, or this eye's dot drawn right after the beam already: one dot an eye a frame)
    RememberDevice(ctx);
    int why = -1;
    laserdotdraw::Seen seen;
    if (DrawInto(which, ctx, eye, k, &why, &seen))
        NoteDrawn(eye, frame, true, seen);
    else
        SayRefusal(why, "at the sky");
}

bool HideGameDot(ID3D11DeviceContext* ctx, const char* drawName, UINT count) {
    const int watch = g_watch.load(std::memory_order_relaxed);
    if (!watch || !ctx || scopeview::Drawing())
        return false;
    const uint32_t frame = g_frame.load(std::memory_order_relaxed);
    if (watch & 2)
        SurveyLightDraw(ctx, drawName, count, frame);
    if (!(watch & 1))
        return false;
    ID3D11PixelShader* ps = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    if (!ps)
        return false;
    ps->Release();  // (only compared)
    if (!IsLightPs(ps))
        return false;
    HideInputs in;
    in.mode = g_mode.load(std::memory_order_relaxed);
    in.armed = frame - g_armFrame.load(std::memory_order_relaxed) <= 1;
    in.ps = laserrows::kLightPs;  // (IsLightPs said so)
    in.lightPs = laserrows::kLightPs;
    ID3D11ShaderResourceView* texture = nullptr;
    if (laserrows::kTextureSlot >= 0 && laserrows::kTextureSlot < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT)
        ctx->PSGetShaderResources(static_cast<UINT>(laserrows::kTextureSlot), 1, &texture);
    in.texture = IsLaserTexture(texture);
    Expect expect;
    const int space = laserrows::kLightSpace;
    if (laserrows::kLightCbSlot >= 0 && laserrows::kLightCbSlot < D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT && space > 0 &&
        space < laserrows::kSpaces && ExpectedNow(frame, overlay::EyePicturesSoFar(), expect) && expect.have[space]) {
        ID3D11Buffer* buffer = nullptr;
        ctx->PSGetConstantBuffers(static_cast<UINT>(laserrows::kLightCbSlot), 1, &buffer);
        if (buffer) {
            std::lock_guard lock(g_uploadMutex);
            if (const NotedUpload* u = NotedLocked(buffer, frame);
                u && u->size == laserrows::kLightCbSize && laserrows::kLightCbOffset + 3 * sizeof(float) <= u->size) {
                float place[3];
                std::memcpy(place, u->bytes + laserrows::kLightCbOffset, sizeof(place));
                in.placeKnown = true;
                in.placeOff = Distance3(place, expect.at[space]);
            }
        }
        if (buffer)
            buffer->Release();
    }
    const bool hide = HideDecision(in) == kHide;
    if (hide) {
        g_skipped.fetch_add(1, std::memory_order_relaxed);
        if (texture && !laserdotdraw::HaveTexture() && laserdotdraw::TakeTexture(ctx, texture))
            Log("Laser dot: the game's LaserProjection texture copied for the mod's dot (%ux%u)", laserrows::kLaserTexture.width,
                laserrows::kLaserTexture.height);
    }
    if (texture)
        texture->Release();
    return hide;
}

bool WatchingUploads() {
    return g_watch.load(std::memory_order_relaxed) != 0;
}

void NoteUpload(ID3D11Resource* resource, const void* bytes, unsigned size) {
    const int watch = g_watch.load(std::memory_order_relaxed);
    if (!watch || !resource || !bytes || size < 16 || size > kUploadMost)
        return;
    if (!(watch & 2) && size != laserrows::kLightCbSize)
        return;
    const uint32_t frame = g_frame.load(std::memory_order_relaxed);
    std::lock_guard lock(g_uploadMutex);
    if (g_uploads.empty())
        g_uploads.resize(kUploads);
    int at = -1;
    if (const auto it = g_uploadAt.find(resource); it != g_uploadAt.end())
        at = it->second;
    if (at < 0) {
        at = g_uploadNext;
        g_uploadNext = (g_uploadNext + 1) % kUploads;
        if (g_uploads[at].resource)
            g_uploadAt.erase(g_uploads[at].resource);
        g_uploadAt[resource] = at;
    }
    NotedUpload& u = g_uploads[at];
    u.resource = resource;
    u.frame = frame;
    u.size = size;
    u.scanned = false;
    u.matchOffset = -1, u.matchSpace = 0, u.matchOff = 0.0f;
    std::memcpy(u.bytes, bytes, size);
}

void OnFrame() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kGameLights))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    const uint32_t frame = g_frame.fetch_add(1, std::memory_order_relaxed) + 1;
    const ULONGLONG now = GetTickCount64();
    static bool s_viewsHeld = false;  // the depth's views held (let go of when everything's off)
    const int mode = g_mode.load(std::memory_order_relaxed);
    int survey = g_survey.load(std::memory_order_relaxed);
    if (survey && now >= g_surveyUntil.load(std::memory_order_relaxed)) {
        if (survey == 3) {
            std::lock_guard lock(g_surveyMutex);
            if (g_surveySaid.empty())
                Log("Laser dot: survey 3: none in %llu s among the constant buffers mapped whole (WRITE_DISCARD, under 16 KB; up to %u bytes of "
                    "each read): the light is computed (H1), its constants come another way (the game's ring of appended constants, or "
                    "UpdateSubresource), or no laser gun was in a hand",
                    static_cast<unsigned long long>(kSurveyMs / 1000), kUploadMost);
            else
                Log("Laser dot: survey 3 over: %d draws matched, %d kinds said", g_surveyMatches, static_cast<int>(g_surveySaid.size()));
        } else {
            Log("Laser dot: survey %d over", survey);
        }
        g_survey.store(0, std::memory_order_relaxed);
        survey = 0;
        UpdateWanted();
    }
    // The hide's arming: no laser gun's body for 2 frames, or not "laserdot 1", and H2 looks no more; survey 3 looks at every draw meanwhile.
    int watch = 0;
    if (mode == 1 && H2Known() && frame - g_armFrame.load(std::memory_order_relaxed) <= 2)
        watch |= 1;
    if (survey == 3)
        watch |= 2;
    g_watch.store(watch, std::memory_order_relaxed);
    if (watch)
        UpdateExpected(frame);
    H1Frame(now);
    // H3: the game's own laser light given no colour while a held laser gun's beam is drawn in a hand (lightmoverun.h), the dot drawn once it is.
    lightmove::WantDark(mode == 1 && !H2Known() && !g_h1Live.load(std::memory_order_relaxed) && frame - g_beamInHand.load(std::memory_order_relaxed) <= 3 &&
                        CanDraw());
    if (!Wanted()) {
        if (s_viewsHeld) {
            laserdotdraw::ReleaseViews();
            s_viewsHeld = false;
        }
        return;
    }
    s_viewsHeld = true;
    // The shaders: compiled once on a thread of their own (no frame waits for the compiler), made on the game's device here.
    if (!g_compileStarted.exchange(true, std::memory_order_relaxed)) {
        g_compileAt = now;
        std::thread([] { laserdotdraw::Compile(); }).detach();
    }
    if (!laserdotdraw::Made() && laserdotdraw::Compiled()) {
        if (ID3D11Device* device = g_device.load(std::memory_order_relaxed)) {
            if (laserdotdraw::Make(device)) {
                if (!g_madeSaid) {
                    g_madeSaid = true;
                    Log("Laser dot: its shaders made (%llu ms after it was first on: compiled on a thread of their own)",
                        static_cast<unsigned long long>(now - g_compileAt));
                }
            } else if (!g_makeFailSaid) {
                g_makeFailSaid = true;
                Log("Laser dot: its shaders, states or buffers couldn't be made on the game's device: no dot");
            }
        }
    } else if (const char* error = nullptr; !g_makeFailSaid && !laserdotdraw::Compiled() && laserdotdraw::CompileFailed(&error)) {
        g_makeFailSaid = true;
        Log("Laser dot: its shaders didn't compile: no dot (%s)", error && *error ? error : "no words");
    }
    if (mode != 0 || survey == 2)
        RayFrame(now, frame);
    // The once-a-second line, while a beam is drawn.
    static ULONGLONG s_said = 0;
    if (now - s_said < 1000)
        return;
    s_said = now;
    const uint32_t beams0 = g_eyes[0].beams.exchange(0), beams1 = g_eyes[1].beams.exchange(0);
    const uint32_t dots0 = g_eyes[0].dots.exchange(0), dots1 = g_eyes[1].dots.exchange(0);
    const uint32_t a = g_anchorA.exchange(0), b = g_anchorB.exchange(0), late = g_parkLate.exchange(0), skipped = g_skipped.exchange(0);
    const uint32_t jumps = g_cutJumps.exchange(0);
    if (!mode || (!beams0 && !beams1))
        return;
    WorldLine line;
    {
        std::lock_guard lock(g_lineMutex);
        line = g_worldLine;
    }
    Latest hit;
    float lastCut = -1.0f, predicted[2][2] = {};
    bool predictedNow[2] = {};
    int predictedSize[2] = {};
    {
        std::lock_guard lock(g_hitMutex);
        hit = g_latest;
        lastCut = g_lastCut;
        for (int e = 0; e < 2; ++e) {
            predictedNow[e] = g_predictedFrame[e] && frame - g_predictedFrame[e] <= 2;
            predicted[e][0] = g_predicted[e][0], predicted[e][1] = g_predicted[e][1];
        }
        predictedSize[0] = g_predictedSize[0], predictedSize[1] = g_predictedSize[1];
    }
    char ray[200], cut[160], hide[120], extra[120] = "", pixels[120];
    switch (hit.state) {
    case kRayHit:
        std::snprintf(ray, sizeof(ray), "%s at %.2f m, material %d, %u frames, %.0f us%s", WhatName(hit.what), hit.distance, hit.material, hit.frames,
                      hit.micros, hit.ownPassed ? " (own body passed)" : "");
        break;
    case kRayNothing:
        std::snprintf(ray, sizeof(ray), "nothing within %.0f m%s", kReach, hit.ownPassed ? " (own body passed)" : "");
        break;
    case kRayLost:
        std::snprintf(ray, sizeof(ray), "lost (none back in %.0f ms)", laserdot::kMaxAgeMs);
        break;
    case kRayOff:
        std::snprintf(ray, sizeof(ray), "the game's ray cast off (ground 0, or left off): no cut");
        break;
    default:
        std::snprintf(ray, sizeof(ray), "waiting");
        break;
    }
    if (lastCut >= 0.0f && line.have)  // (eye 0's last: its line crossing the hit's plane; the world point to the millimetre, for the head's runs)
        std::snprintf(cut, sizeof(cut), "%.2f m, the dot at (%.3f %.3f %.3f) in the world", lastCut, line.E[0] + lastCut * line.D[0],
                      line.E[1] + lastCut * line.D[1], line.E[2] + lastCut * line.D[2]);
    else
        std::snprintf(cut, sizeof(cut), "none (to %.0f m)", laserrows::kRadius);
    // Its middle in each eye's picture (pixels from its top left), as tools\laserdotpics.ps1 takes it.
    if (predictedNow[0] && predictedNow[1])
        std::snprintf(pixels, sizeof(pixels), "; the dot at L (%.1f %.1f) R (%.1f %.1f) of %dx%d", predicted[0][0], predicted[0][1], predicted[1][0],
                      predicted[1][1], predictedSize[0], predictedSize[1]);
    else
        std::snprintf(pixels, sizeof(pixels), "; the dot's pixels not known (no cut in both eyes)");
    if (mode == 2)
        std::snprintf(hide, sizeof(hide), "the game's dot shown too (laserdot 2)");
    else if (H2Known())
        std::snprintf(hide, sizeof(hide), "the game's dot: %u draws skipped (H2)", skipped);
    else if (g_h1Live.load(std::memory_order_relaxed))
        std::snprintf(hide, sizeof(hide), "the game's dot: its intensity 0 in its data (H1)");
    else if (lightmove::LaserDark())
        std::snprintf(hide, sizeof(hide), "the game's laser light given no colour (H3)");
    else
        std::snprintf(hide, sizeof(hide), "the game's dot can't be hidden yet: none drawn");
    if (late || jumps)
        std::snprintf(extra, sizeof(extra), "; %u parked for another frame, %u cut jumps", late, jumps);
    Log("Laser dot: %s: drawn L %u/%u R %u/%u (%s); line from (%.3f %.3f %.3f) along (%.4f %.4f %.4f); ray: %s; cut %s%s; %s%s",
        RowName(g_lastRow.load(std::memory_order_relaxed)), dots0, beams0, dots1, beams1, a && b ? "A+B" : a ? "A" : b ? "B" : "-", line.E[0], line.E[1],
        line.E[2], line.D[0], line.D[1], line.D[2], ray, cut, pixels, hide, extra);
}

}  // namespace laserdot
