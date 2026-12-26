#include "jethuddraw.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_set>

#include "effects.h"
#include "camera.h"
#include "fullcamrun.h"
#include "jetcalm.h"
#include "jetsteer.h"
#include "log.h"
#include "mountseat.h"
#include "shaders.h"
#include "skin.h"

namespace jethud {

std::atomic<bool> g_active{false};

namespace {

constexpr ULONGLONG kStale = 500;       // ms without a build of the jet's picture: nothing is drawn by it
constexpr ULONGLONG kUnseen = 10000;    // ms in the seat without one: said once
constexpr size_t kEyeAt = 320, kViewAt = 48, kProjectionAt = 112, kTurnedAt = 240;

// weapon.txt's words (SetWords; read by the draws and the view builder).
std::atomic<int> g_on{Words{}.on}, g_log{0}, g_boxes{Words{}.boxes}, g_roll{Words{}.roll}, g_boxLag{0};
std::atomic<float> g_depth{0.0f}, g_scale{1.0f}, g_boxScale{1.0f}, g_boxWide{kLayerWide};

// The builds, and the eyes' view constants by the buffer they went into: under g_lock.
SRWLOCK g_lock = SRWLOCK_INIT;
Ring g_ring;
struct View {
    ID3D11Resource* buffer = nullptr;
    uint8_t bytes[352] = {};
} g_views[8];
int g_nextView = 0;

// The pixel shaders whose code names a vehicle's HUD texture ("texture_vehicleHud": the glass in the vehicles that have one).
std::mutex g_shaderLock;
std::unordered_set<ID3D11PixelShader*> g_hudShaders;

enum Why { kDrawn, kShape, kOtherMesh, kNotTold, kNoView, kNoBuild, kScripted, kTooFar, kNotBound, kWhys };
const char* const kWhyNames[kWhys] = {"drawn from the game camera's place",
                                      "another mesh by its vertices",
                                      "another mesh by its place",
                                      "not told as the glass (one told already)",
                                      "no view constants of an eye's bound",
                                      "their eye no build's",
                                      "in a scripted shot, its own place not read",
                                      "too far a move",
                                      "not drawn with the copy"};
struct Stats {
    uint32_t why[kWhys] = {};
    uint32_t eye[2] = {};
    uint32_t placed = 0, fromTable = 0;
    float matchWorst = 0.0f, matchNearest = -1.0f;  // metres
    float moveMost = 0.0f;
    float hangsOff = 0.0f, turnedOff = 0.0f;  // (degrees between the ways the two look; -1 the build's not known)
    // hangsOff: the most between the mesh's camera by its own place and the build's game camera
    float placeNearest = -1.0f;  // the nearest world matrix of a draw taken for another mesh
    Found last;
    float lastMove[3] = {};
    float seenRight[2] = {}, seenUp[2] = {}, gameOff[2] = {};  // each eye: where the glass's middle is seen, degrees; how far the game had it from there
    bool seen[2] = {};
    float turned = 0.0f;                 // degrees the glass was turned for the head's up, the last
    uint32_t layers = 0, noLayer = 0;    // pictures whose target boxes were laid on their targets; whose glass had no camera to lay them by
    float layerFov = 0.0f;               // the game camera's angle they were laid by, radians
};
std::mutex g_statLock;  // (a draw or two a frame)
Stats g_stats;
std::string g_how, g_howOther;  // the last glass-shaped draw's own description (Describe), and another's of the same counts, taken when asked for
bool g_wantHow = false, g_wantOther = false;  // ... asked for
bool g_told = false;     // a draw was told as the glass by its shader, its picture or its place since the game started
bool g_saidSeat = false, g_saidUnseen = false;  // said since the seat was taken
ULONGLONG g_seatFrom = 0, g_saidAt = 0;

// This frame's glass as drawn, for the HUD's layer (TakeLayer): each eye's view, and the game's camera of the last few pictures. Under g_statLock.
struct Axes {
    float right[3], up[3], ahead[3];
};
struct {
    bool eye[2] = {};
    float view[2][16] = {}, projection[2][16] = {};
    Axes now = {}, kept[kMostLag + 1] = {};  // (kept: newest first)
    int count = 0;
    float fov = kGameFov;
} g_layer;

template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

// What a draw is drawn with, for the log: read once a second at most.
std::string Describe(ID3D11DeviceContext* ctx, int which, UINT count, UINT start, INT base, UINT instances, const Shape& shape) {
    char text[1600];
    int used = 0;
    const auto add = [&](const char* format, auto... args) {
        if (used < static_cast<int>(sizeof(text)) - 1)
            used += std::max(0, std::snprintf(text + used, sizeof(text) - used, format, args...));
    };
    ID3D11PixelShader* ps = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    ctx->VSGetShader(&vs, nullptr, nullptr);
    bool named = false;
    {
        std::lock_guard lock(g_shaderLock);
        named = ps && g_hudShaders.count(ps) != 0;
    }
    add("%u indices from %u base %d x%u on %s context, stride %u, its vertex buffer %u bytes; pixel shader %016llx (%s), vertex shader %016llx", count, start, base,
        instances, which == 0 ? "the immediate" : "a deferred", shape.stride, shape.bytes, static_cast<unsigned long long>(shaders::ChecksumOf(ps)),
        named ? "its code names a vehicle's HUD" : "no vehicle's HUD named in its code", static_cast<unsigned long long>(shaders::ChecksumOfVs(vs)));
    Drop(ps);
    Drop(vs);
    ID3D11ShaderResourceView* views[8] = {};
    ctx->PSGetShaderResources(0, 8, views);
    add("; its pictures");
    for (int i = 0; i < 8; ++i) {
        if (!views[i])
            continue;
        ID3D11Resource* resource = nullptr;
        views[i]->GetResource(&resource);
        ID3D11Texture2D* picture = nullptr;
        if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&picture)))) {
            D3D11_TEXTURE2D_DESC d;
            picture->GetDesc(&d);
            add(" t%d %ux%u format %d%s", i, d.Width, d.Height, static_cast<int>(d.Format), d.BindFlags & D3D11_BIND_RENDER_TARGET ? " (drawn into)" : "");
        }
        Drop(picture);
        Drop(resource);
        Drop(views[i]);
    }
    ID3D11Buffer* constants[8] = {};
    ctx->VSGetConstantBuffers(0, 8, constants);
    add("; its vertex shader's constants");
    for (int i = 0; i < 8; ++i) {
        if (!constants[i])
            continue;
        D3D11_BUFFER_DESC d;
        constants[i]->GetDesc(&d);
        add(" b%d %u", i, d.ByteWidth);
        Drop(constants[i]);
    }
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4];
    UINT mask = 0, ref = 0;
    ctx->OMGetBlendState(&blend, factor, &mask);
    if (blend) {
        D3D11_BLEND_DESC d;
        blend->GetDesc(&d);
        add("; blend %d (%d, %d)", d.RenderTarget[0].BlendEnable, static_cast<int>(d.RenderTarget[0].SrcBlend), static_cast<int>(d.RenderTarget[0].DestBlend));
    }
    Drop(blend);
    ID3D11DepthStencilState* depth = nullptr;
    ctx->OMGetDepthStencilState(&depth, &ref);
    if (depth) {
        D3D11_DEPTH_STENCIL_DESC d;
        depth->GetDesc(&d);
        add("; depth test %d (%d) write %d, stencil %u", d.DepthEnable, static_cast<int>(d.DepthFunc), static_cast<int>(d.DepthWriteMask), ref);
    }
    Drop(depth);
    ID3D11RenderTargetView* target = nullptr;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (target) {
        ID3D11Resource* resource = nullptr;
        target->GetResource(&resource);
        ID3D11Texture2D* picture = nullptr;
        if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&picture)))) {
            D3D11_TEXTURE2D_DESC d;
            picture->GetDesc(&d);
            add("; into %ux%u format %d", d.Width, d.Height, static_cast<int>(d.Format));
        }
        Drop(picture);
        Drop(resource);
    }
    Drop(target);
    return text;
}

// The glass by what it's drawn with: its shader's code names a vehicle's HUD, or a texture it reads is one that is drawn into (the UI's own picture).
bool ToldByShader(ID3D11DeviceContext* ctx) {
    ID3D11PixelShader* ps = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    bool told = false;
    if (ps) {
        std::lock_guard lock(g_shaderLock);
        told = g_hudShaders.count(ps) != 0;
    }
    Drop(ps);
    if (told)
        return true;
    ID3D11ShaderResourceView* views[4] = {};
    ctx->PSGetShaderResources(0, 4, views);
    for (ID3D11ShaderResourceView*& v : views) {
        ID3D11Resource* resource = nullptr;
        ID3D11Texture2D* picture = nullptr;
        if (v && !told) {
            v->GetResource(&resource);
            if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&picture)))) {
                D3D11_TEXTURE2D_DESC d;
                picture->GetDesc(&d);
                told = (d.BindFlags & D3D11_BIND_RENDER_TARGET) != 0;
            }
        }
        Drop(picture);
        Drop(resource);
        Drop(v);
    }
    return told;
}

Shape ShapeOf(ID3D11DeviceContext* ctx) {
    Shape s;
    ID3D11Buffer* vertices = nullptr;
    UINT stride = 0, offset = 0;
    ctx->IAGetVertexBuffers(0, 1, &vertices, &stride, &offset);
    s.stride = stride;
    if (vertices) {
        D3D11_BUFFER_DESC d;
        vertices->GetDesc(&d);
        s.bytes = d.ByteWidth;
        s.dynamic = d.Usage == D3D11_USAGE_DYNAMIC;
        vertices->Release();
    }
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ctx->IAGetPrimitiveTopology(&topology);
    s.triangles = topology == D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    return s;
}

// The head's rows (right, up, back) out of an eye's view constants.
void RowsOf(const float* block, float rows9[9]) {
    const float* v = block + kViewAt / 4;
    const float sign = block[kProjectionAt / 4 + 14] < 0.0f ? 1.0f : -1.0f;  // (the view's z row the camera's back row, or its forward)
    for (int i = 0; i < 3; ++i)
        rows9[i] = v[i], rows9[3 + i] = v[4 + i], rows9[6 + i] = sign * v[8 + i];
}

// a b, rows, column vectors.
void Times(const float* a, const float* b, float* out) {
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            out[4 * r + c] = a[4 * r] * b[c] + a[4 * r + 1] * b[4 + c] + a[4 * r + 2] * b[8 + c] + a[4 * r + 3] * b[12 + c];
}

// One line of what became of the glass's draws since the last (weapon.txt "jethudlog 1"), from the view builder's thread.
void Say(float seconds) {
    Stats s;
    std::string how;
    {
        std::lock_guard lock(g_statLock);
        s = g_stats;
        g_stats = Stats{};
        how = !g_how.empty() ? g_how : g_howOther;
        g_wantHow = g_wantOther = true;
    }
    char left[400] = "";
    int used = 0;
    for (int w = kDrawn + 1; w < kWhys; ++w)
        if (s.why[w] && used < 360)
            used += std::max(0, std::snprintf(left + used, sizeof(left) - used, "%s%u %s", used ? ", " : "", s.why[w], kWhyNames[w]));
    if (!s.why[kDrawn]) {
        Log("Helmet display: none drawn from the game camera's place in %.1f s; as the game drew them: %s (the nearest build's eye %.4f m off, the nearest world "
            "matrix %.1f m)%s%s",
            seconds, used ? left : "no draw of 1536 indices from 0 at all", s.matchNearest, s.placeNearest, how.empty() ? "" : " | the last: ", how.c_str());
        return;
    }
    const Build& b = s.last.build;
    Log("Helmet display: %u drawn from the game camera's place in %.1f s (left %u, right %u), %s; %u by the mesh's own place (its camera %.1f mm at most from the "
        "build's, looking %.2f degrees from it), %u with a view uploaded on another thread; the draw's eye %.2f mm at most from its build's; moved %.3f m at most, the last %.3f %.3f %.3f "
        "(build %u%s, eye %d); its middle seen %.1f right %.1f up in the left picture, %.1f right %.1f up in the right (the game had it %.1f and %.1f degrees "
        "from there); turned %.1f degrees upright; the target boxes laid on their targets in %u pictures (not in %u), by %.1f degrees; "
        "left to the game: %s | %s",
        s.why[kDrawn], seconds, s.eye[0], s.eye[1], g_depth.load() > 0.0f ? "at a depth (jethuddepth)" : "at infinity", s.placed, s.hangsOff * 1000.0f, s.turnedOff, s.fromTable,
        s.matchWorst * 1000.0f, s.moveMost, s.lastMove[0], s.lastMove[1], s.lastMove[2], b.serial, b.scripted ? ", a scripted shot" : "", s.last.eye, s.seenRight[0],
        s.seenUp[0], s.seenRight[1], s.seenUp[1], s.gameOff[0], s.gameOff[1], s.turned, s.layers, s.noLayer, s.layerFov * 57.2957795f, used ? left : "none", how.c_str());
}

// weapon.txt "jetcalm" (jetcalm.h): where the circle is drawn, the head's own direction without its tremble as long as the game's aim is close to it (the view
// builder's own).
void Calm(const jetseat::Frame& jet, Build& b) {
    static jetcalm::Head s_head;
    float q[4], yaw = 0.0f, pitch = 0.0f;
    if (!jetcalm::g_on.load(std::memory_order_relaxed) || b.scripted || !b.haveAhead || !camera::FrameHead(q)) {
        s_head.have = false;
        return;
    }
    static LARGE_INTEGER s_frequency{};
    LARGE_INTEGER now;
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    QueryPerformanceCounter(&now);
    jetseat::HeadAngles(q, yaw, pitch);
    static double s_band = jetcalm::kBandGun;
    const double at = static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
    jetcalm::BandStep(s_band, jetcalm::BandFor(jetcalm::g_weapon.load(std::memory_order_relaxed)), at - s_head.at);
    jetcalm::HeadStep(s_head, yaw, pitch, at);
    if (!s_head.have)
        return;
    double way[3];
    jetsteer::Direction(s_head.calm[0], s_head.calm[1], way);
    const float look[3] = {static_cast<float>(way[0]), static_cast<float>(way[1]), static_cast<float>(way[2])};
    float aim[3], shown[3];
    jetseat::IntoJet(jet, b.ahead, aim);
    jetcalm::Shown(aim, look, shown, s_band);
    jetseat::OutOfJet(jet, shown, b.shown);
    b.haveShown = true;
}

void Count(Why why) {
    std::lock_guard lock(g_statLock);
    ++g_stats.why[why];
}

}  // namespace

void NoteBuild(const jetseat::Frame* jet, const float* gameEye, const float* gameRows, bool scripted, const float* left, const float* right, float gameFov) {
    static HeldAhead s_ahead;  // (the view builder's own)
    static float s_fov = kGameFov;
    const bool on = jet && g_on.load(std::memory_order_relaxed) != 0 && mountseat::Jet() == jetseat::Kind::kBack;
    if (!on) {
        if (g_active.exchange(false, std::memory_order_relaxed)) {
            AcquireSRWLockExclusive(&g_lock);
            g_ring.Clear();
            for (View& v : g_views)
                v.buffer = nullptr;
            ReleaseSRWLockExclusive(&g_lock);
            s_ahead.have = false;
            std::lock_guard lock(g_statLock);
            g_layer = {};
        }
        if (mountseat::Jet() == jetseat::Kind::kNone)
            g_saidSeat = g_saidUnseen = false, g_seatFrom = 0;
        return;
    }
    const float frame9[9] = {jet->right[0], jet->right[1], jet->right[2], jet->up[0], jet->up[1], jet->up[2], jet->back[0], jet->back[1], jet->back[2]};
    const ULONGLONG now = GetTickCount64();
    Build b;
    for (int i = 0; i < 3; ++i) {
        b.eye[0][i] = left[12 + i], b.eye[1][i] = right[12 + i];
        b.game[i] = gameEye[i];
        b.middle[i] = 0.5f * (left[12 + i] + right[12 + i]);
    }
    b.scripted = scripted;
    b.at = now;
    if (gameFov > 0.05f && gameFov < 2.5f)
        s_fov = gameFov;
    b.fov = s_fov;
    if (gameRows) {
        for (int i = 0; i < 3; ++i)
            b.ahead[i] = -gameRows[6 + i];
        b.haveAhead = true;
        if (!scripted)
            s_ahead.Fresh(frame9, b.ahead);
    } else if (!scripted) {
        b.haveAhead = s_ahead.Get(frame9, b.ahead);
    }
    Calm(*jet, b);
    AcquireSRWLockExclusive(&g_lock);
    g_ring.Note(b);
    ReleaseSRWLockExclusive(&g_lock);
    if (!g_active.exchange(true, std::memory_order_relaxed)) {
        g_saidAt = now;
        if (!g_seatFrom)
            g_seatFrom = now;
        std::lock_guard lock(g_statLock);
        g_stats = Stats{};
        g_how.clear();
        g_howOther.clear();
        g_wantHow = g_wantOther = true;
    }
    // The first glass drawn since the seat was taken, and none at all for a while: said whatever jethudlog says.
    bool first = false, unseen = false;
    if (!g_saidSeat || !g_saidUnseen) {
        std::lock_guard lock(g_statLock);
        first = !g_saidSeat && g_stats.why[kDrawn] >= 2;
        unseen = !g_saidSeat && !g_saidUnseen && now - g_seatFrom > kUnseen && !g_stats.why[kDrawn];
    }
    const bool log = g_log.load(std::memory_order_relaxed) != 0;
    if (first) {
        g_saidSeat = true;
        Log("Helmet display: drawn from the game camera's own place for each eye (weapon.txt jethud 0: as the game draws it)");
    }
    if (unseen)
        g_saidUnseen = true;
    if (first || unseen || (log && now - g_saidAt >= 1000)) {
        Say(static_cast<float>(now - g_saidAt) * 0.001f);
        g_saidAt = now;
    }
}

void NoteView(ID3D11Resource* buffer, const uint8_t* bytes) {
    float eye[3];
    std::memcpy(eye, bytes + kEyeAt, sizeof(eye));
    Found f;
    AcquireSRWLockExclusive(&g_lock);
    View* at = nullptr;
    for (View& v : g_views)
        if (v.buffer == buffer)
            at = &v;
    if (g_ring.Match(eye, f)) {
        if (!at) {
            at = &g_views[g_nextView];
            g_nextView = (g_nextView + 1) % 8;
        }
        at->buffer = buffer;
        std::memcpy(at->bytes, bytes, sizeof(at->bytes));
    } else if (at) {
        at->buffer = nullptr;  // (refilled with a view that is no eye's)
    }
    ReleaseSRWLockExclusive(&g_lock);
}

void NoteShader(ID3D11PixelShader* ps, const void* code, size_t size) {
    static constexpr char kName[] = "vehicleHud";
    const auto* p = static_cast<const char*>(code);
    const bool hud = p && std::search(p, p + size, kName, kName + sizeof(kName) - 1) != p + size;
    std::lock_guard lock(g_shaderLock);
    if (hud)
        g_hudShaders.insert(ps);
    else if (!g_hudShaders.empty())
        g_hudShaders.erase(ps);  // (a pointer handed out again)
}

bool Draw(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base, UINT instances, const std::function<void()>& draw) {
    const Shape shape = ShapeOf(ctx);
    const bool shaped = VisorShape(shape);
    bool wanted = false;
    {
        std::lock_guard lock(g_statLock);
        std::swap(wanted, shaped ? g_wantHow : g_wantOther);
    }
    if (wanted) {
        std::string how = Describe(ctx, which, count, start, base, instances, shape);
        std::lock_guard lock(g_statLock);
        (shaped ? g_how : g_howOther) = std::move(how);
    }
    if (!shaped) {
        Count(kShape);
        return false;
    }
    // Its view constants: this thread's last, or whichever thread's went into the buffer that's bound.
    ID3D11Buffer* bound[8] = {};
    ctx->VSGetConstantBuffers(0, 8, bound);
    for (ID3D11Buffer* b : bound)
        if (b)
            b->Release();  // (told apart by their pointers alone: the context holds them)
    const auto isBound = [&](const ID3D11Resource* r) { return r && std::any_of(std::begin(bound), std::end(bound), [r](ID3D11Buffer* b) { return b == r; }); };
    ID3D11Resource* resource = nullptr;
    alignas(16) uint8_t view[352];
    bool have = false, table = false;
    if (const uint8_t* last = skin::LatestViewConstants(resource); last && isBound(resource)) {
        std::memcpy(view, last, sizeof(view));
        have = true;
    }
    float eye[3];
    Found found;
    bool matched = false;
    AcquireSRWLockShared(&g_lock);
    if (!have)
        for (const View& v : g_views)
            if (!have && v.buffer && isBound(v.buffer)) {
                resource = v.buffer;
                std::memcpy(view, v.bytes, sizeof(view));
                have = table = true;
            }
    if (have) {
        std::memcpy(eye, view + kEyeAt, sizeof(eye));
        matched = g_ring.Match(eye, found);
    }
    ReleaseSRWLockShared(&g_lock);
    if (!have) {
        Count(kNoView);
        return false;
    }
    if (!matched || GetTickCount64() - found.build.at > kStale) {
        std::lock_guard lock(g_statLock);
        ++g_stats.why[kNoBuild];
        if (found.off >= 0.0f && (g_stats.matchNearest < 0.0f || found.off < g_stats.matchNearest))
            g_stats.matchNearest = found.off;
        return false;
    }
    // Where the mesh is by its own draw's constants: what it hangs from exactly, whichever build it came with.
    const Build& b = found.build;
    Placement place;
    bool placed = false;
    float nearest = -1.0f;
    if (g_on.load(std::memory_order_relaxed) != 2)
        for (ID3D11Buffer* c : bound) {
            unsigned int size = 0;
            uint32_t serial = 0;
            const uint8_t* block = c && !placed ? skin::LatestBlockOf(c, size, serial) : nullptr;
            float off = -1.0f;
            if (block && FindPlacement(reinterpret_cast<const float*>(block), static_cast<int>(size / 4), b.game, b.scripted ? kScriptedFarthest : kVisorFarthest,
                                       place, off))
                placed = true;
            if (off >= 0.0f && (nearest < 0.0f || off < nearest))
                nearest = off;
        }
    if (!placed && nearest >= 0.0f) {
        std::lock_guard lock(g_statLock);
        ++g_stats.why[kOtherMesh];
        if (g_stats.placeNearest < 0.0f || nearest < g_stats.placeNearest)
            g_stats.placeNearest = nearest;
        return false;
    }
    const bool told = placed || ToldByShader(ctx);
    {
        std::lock_guard lock(g_statLock);
        if (told)
            g_told = true;
        else if (g_told) {  // (none told yet: taken by its counts and its vertices alone)
            ++g_stats.why[kNotTold];
            return false;
        }
    }
    if (b.scripted && !placed) {
        Count(kScripted);
        return false;
    }
    float camera[3];
    if (placed)
        CameraOf(place, kVisorHung, camera);
    else
        std::memcpy(camera, b.game, sizeof(camera));
    const float* ahead = placed ? place.ahead : b.ahead;
    const bool haveAhead = placed || b.haveAhead;
    float delta[3], move[16];
    Delta(camera, eye, b.middle, ahead, kVisorNear, g_depth.load(std::memory_order_relaxed), haveAhead ? g_scale.load(std::memory_order_relaxed) : 1.0f, delta);
    if (!Sane(delta)) {
        Count(kTooFar);
        return false;
    }
    // Upright for the head, turned about the aim's own line; and the matrix the glass's shader takes (less cameraPos) moved here, from differences alone.
    float rows[9], turn[9], relative[16], turned = 0.0f;
    RowsOf(reinterpret_cast<const float*>(view), rows);
    const bool upright = placed && g_roll.load(std::memory_order_relaxed) && Upright(place.ahead, place.up, rows + 3, turn, turned);
    if (!upright)
        for (int i = 0; i < 9; ++i)
            turn[i] = i % 4 == 0 ? 1.0f : 0.0f;
    if (b.haveShown && haveAhead)
        jetcalm::Swing(ahead, b.shown, turn);  // (the circle calm: at most jetcalm.h's band from the game's own aim)
    TurnAndMove(turn, camera, eye, delta, move, relative);
    alignas(16) uint8_t moved[352];
    std::memcpy(moved, view, sizeof(moved));
    Times(reinterpret_cast<const float*>(view + kTurnedAt), relative, reinterpret_cast<float*>(moved + kTurnedAt));
    if (!effects::DrawMovedBy(which, ctx, move, 1 | 2, draw, resource, moved)) {
        Count(kNotBound);
        return false;
    }
    // (For the log: where the glass's middle is seen in this eye's picture, and how far from there the game's own draw had it.)
    float right = 0.0f, up = 0.0f, gameOff = 0.0f;
    bool seen = false;
    if (haveAhead) {
        float now[3], before[3];
        for (int i = 0; i < 3; ++i) {
            before[i] = camera[i] + ahead[i] * kVisorNear - eye[i];
            now[i] = before[i] + delta[i];
        }
        seen = InPicture(rows, now, right, up);
        const float l = Length3(before) * Length3(now);
        gameOff = l > 1e-6f ? std::acos(std::clamp(Dot3(before, now) / l, -1.0f, 1.0f)) * 57.2957795f : 0.0f;
    }
    std::lock_guard lock(g_statLock);
    Stats& s = g_stats;
    ++s.why[kDrawn];
    ++s.eye[found.eye];
    s.placed += placed;
    s.fromTable += table;
    s.matchWorst = std::max(s.matchWorst, found.off);
    s.moveMost = std::max(s.moveMost, Length3(delta));
    if (placed) {
        const float d[3] = {camera[0] - b.game[0], camera[1] - b.game[1], camera[2] - b.game[2]};
        s.hangsOff = std::max(s.hangsOff, Length3(d));
        s.turnedOff = b.haveAhead ? std::acos(std::clamp(Dot3(place.ahead, b.ahead), -1.0f, 1.0f)) * 57.2957795f : -1.0f;
    }
    s.last = found;
    std::memcpy(s.lastMove, delta, sizeof(delta));
    s.seen[found.eye] = seen;
    s.seenRight[found.eye] = right, s.seenUp[found.eye] = up, s.gameOff[found.eye] = gameOff;
    s.turned = turned;
    // ... and for the HUD's layer (TakeLayer): the game's camera as it stood for this very glass, and this eye's view.
    if (placed) {
        std::memcpy(g_layer.view[found.eye], view + kViewAt, sizeof(g_layer.view[0]));
        std::memcpy(g_layer.projection[found.eye], view + kProjectionAt, sizeof(g_layer.projection[0]));
        const float *a = place.ahead, *u = place.up;
        const float r[3] = {a[1] * u[2] - a[2] * u[1], a[2] * u[0] - a[0] * u[2], a[0] * u[1] - a[1] * u[0]};
        std::memcpy(g_layer.now.right, r, sizeof(r));
        std::memcpy(g_layer.now.up, u, sizeof(r));
        std::memcpy(g_layer.now.ahead, a, sizeof(r));
        g_layer.fov = b.fov > 0.0f ? b.fov : kGameFov;
        g_layer.eye[found.eye] = true;
    }
    return true;
}

void SetWords(const Words& given) {
    const Words w = Kept(given);
    const int before = g_on.exchange(w.on);
    const float depth = g_depth.exchange(w.depth), scale = g_scale.exchange(w.scale);
    if (before != w.on || depth != w.depth || scale != w.scale) {
        char depthText[48] = "at infinity";
        if (w.depth > 0.0f)
            std::snprintf(depthText, sizeof(depthText), "at %.2f m (jethuddepth)", w.depth);
        if (w.on)
            Log("Helmet display: in the jet's back seat drawn from the game camera's own place for each eye, %s, %.2f times its size%s (jethud %d)", depthText, w.scale,
                w.on == 2 ? ", placed by the view's build alone" : "", w.on);
        else
            Log("Helmet display: as the game draws it (jethud 0)");
    }
    if (g_roll.exchange(w.roll) != w.roll)
        Log("Helmet display: %s", w.roll ? "upright for the head (jethudroll 1)" : "rolled as the game's camera is (jethudroll 0)");
    if (g_boxes.exchange(w.boxes) != w.boxes)
        Log("Helmet display: the target boxes %s", w.boxes == 1   ? "laid on their targets in the jet's back seat (jethudboxes 1)"
                                                   : w.boxes == 2 ? "as the game draws them, over the head's picture (jethudboxes 2)"
                                                                  : "taken off with the HUD's orange, as before (jethudboxes 0)");
    const float boxScale = g_boxScale.exchange(w.boxScale), boxWide = g_boxWide.exchange(w.boxWide);
    if (const int lag = g_boxLag.exchange(w.boxLag); lag != w.boxLag || boxScale != w.boxScale || boxWide != w.boxWide)
        Log("Helmet display: the target boxes' angles off the aim %.3f times the game's, their layer %.2f times as wide as high (jethudboxscale), by its camera of %d "
            "pictures ago (jethudboxlag)", w.boxScale, w.boxWide, w.boxLag);
    if (g_log.exchange(w.log) != w.log)
        Log("Helmet display: %s", w.log ? "a line a second in the jet's back seat (jethudlog 1)" : "no lines (jethudlog 0)");
}

bool LayerReady() {
    if (fullcamrun::On())
        return g_boxes.load(std::memory_order_relaxed) == 1 && fullcamrun::LayerReady();
    if (!Active() || g_boxes.load(std::memory_order_relaxed) != 1)
        return false;
    std::lock_guard lock(g_statLock);
    return g_layer.eye[0] && g_layer.eye[1];
}

bool TakeLayer(Layer& out) {
    if (fullcamrun::On())
        return fullcamrun::TakeLayer(out) && g_boxes.load(std::memory_order_relaxed) == 1;
    if (!Active())
        return false;
    std::lock_guard lock(g_statLock);
    const bool ready = g_layer.eye[0] && g_layer.eye[1], wanted = g_boxes.load(std::memory_order_relaxed) == 1;
    g_layer.eye[0] = g_layer.eye[1] = false;
    if (!ready) {
        g_stats.noLayer += wanted;
        return false;
    }
    for (int i = kMostLag; i > 0; --i)
        g_layer.kept[i] = g_layer.kept[i - 1];
    g_layer.kept[0] = g_layer.now;
    g_layer.count = std::min(g_layer.count + 1, kMostLag + 1);
    if (!wanted)
        return false;
    const Axes& a = g_layer.kept[std::min(g_boxLag.load(std::memory_order_relaxed), g_layer.count - 1)];
    const float tanUp = std::tan(0.5f * g_layer.fov) * g_boxScale.load(std::memory_order_relaxed);
    for (int e = 0; e < 2; ++e)
        if (!LayerFor(g_layer.view[e], g_layer.projection[e], a.right, a.up, a.ahead, tanUp, g_boxWide.load(std::memory_order_relaxed), out.to[e])) {
            ++g_stats.noLayer;
            return false;
        }
    ++g_stats.layers;
    g_stats.layerFov = g_layer.fov;
    return true;
}

bool KeepOrange() {
    const int boxes = g_boxes.load(std::memory_order_relaxed);
    if (!boxes || !g_on.load(std::memory_order_relaxed))
        return false;
    const jetseat::Kind seat = mountseat::Jet();
    return seat != jetseat::Kind::kNone && (seat != jetseat::Kind::kBack || boxes == 2 || !LayerReady());
}

float HudDepth(float otherwise) {
    return g_boxes.load(std::memory_order_relaxed) && g_on.load(std::memory_order_relaxed) && (mountseat::Jet() == jetseat::Kind::kBack || fullcamrun::On())
               ? g_depth.load(std::memory_order_relaxed)
               : otherwise;
}

}  // namespace jethud
