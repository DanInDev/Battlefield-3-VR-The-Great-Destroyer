#include "scenebagrun.h"

#include <windows.h>

#include <d3d11.h>

#include <cmath>
#include <mutex>

#include "gripicon.h"
#include "gripicon_run.h"
#include "log.h"
#include "scenebag.h"
#include "scenebagdraw.h"
#include "weaponwords.h"

namespace {

std::mutex g_mutex;  // those below
scenebag::State g_state;
struct Tally {
    int pictures = 0, masks = 0, placed = 0, open = 0;
    float most = 0.0f;
} g_tally;
bool g_placed = false;               // its place read in this picture
std::atomic<bool> g_over{false};     // it's over his head
std::atomic<int> g_missed{0};        // pictures that went out with the right eye's half never laid
std::atomic<unsigned long long> g_askedAt{0};

double Now() {
    static const double s_each = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return static_cast<double>(c.QuadPart) * s_each;
}

bool Wanted() { return g_over.load(std::memory_order_relaxed); }

// An eye's picture is going out: its mask. (camera: what the picture was drawn with.)
void EyePicture(ID3D11DeviceContext* ctx, int eye, const gripicon::Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane, bool) {
    if (!ctx || !Wanted() || ctx->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        return;
    const double now = Now();
    scenebagdraw::Eye e;
    {
        std::lock_guard lock(g_mutex);
        if (!scenebag::Dark(g_state, camera.eye, now, e.cut)) {
            g_over.store(false, std::memory_order_relaxed);
            Log("Scene bag: gone after %.2f s, %.0f cm up: %d pictures of it, its own place read in %d of them (the others by the scene's time), %d eyes' masks; the right eye's never laid in %d", now - g_state.since,
                static_cast<double>(g_tally.most * 100.0f), g_tally.pictures, g_tally.placed, g_tally.masks, g_missed.exchange(0, std::memory_order_relaxed));
            return;
        }
        if (eye == 0)
            ++g_tally.pictures, g_tally.placed += g_placed, g_placed = false;
        g_tally.most = (std::max)(g_tally.most, g_state.rise);
    }
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    const char* why = nullptr;
    const bool ready = scenebagdraw::Ready(device, &why);
    if (device)
        device->Release();
    static bool s_said = false;
    if (why && !s_said) {
        s_said = true;
        Log("Scene bag: its dark can't be drawn: %s", why);
    }
    if (!ready || !(camera.fov > 0.0f && camera.fov < 3.0f))
        return;
    e.window[1] = std::tan(0.5f * camera.fov), e.window[0] = e.window[1] * camera.aspect;
    e.off[0] = camera.off[eye][0], e.off[1] = camera.off[eye][1];
    for (int i = 0; i < 3; ++i)
        e.up[i] = camera.rows[3 * i + 1];
    if (farPlane > nearPlane && nearPlane > 0.0f)
        e.k = farPlane / (farPlane - nearPlane), e.near_ = nearPlane * e.k;
    if (scenebagdraw::Mask(ctx, eye, e, depth)) {
        std::lock_guard lock(g_mutex);
        ++g_tally.masks;
    }
}

}  // namespace

namespace scenebagrun {

std::atomic<bool> g_on{scenebag::kOnByDefault};

void ReadWord(char* text) {
    bool on = scenebag::kOnByDefault;
    constexpr char kWord[] = "scenebag";
    if (text)
        for (char* at = text; (at = const_cast<char*>(weaponwords::WordAt(at, kWord))) != nullptr;) {
            const char* p = at + sizeof(kWord) - 1;
            while (*p == ' ' || *p == '\t')
                ++p;
            on = *p != '0';
            while (at != text && at[-1] != '\n')
                --at;
            for (; *at && *at != '\n'; ++at)
                *at = ' ';
        }
    if (on) {
        scenebagdraw::Start();
        gripicon::AlsoEyes(EyePicture, Wanted, 1);
    }
    static int s_said = -1;
    g_on.store(on, std::memory_order_relaxed);
    if (!on)
        g_over.store(false, std::memory_order_relaxed);
    if (s_said == static_cast<int>(on))
        return;
    s_said = on;
    Log("Scene bag: %s", on ? "dark under the bag at Fear No Evil's end, till it's pulled off (weapon.txt scenebag 1, the default: scenebag.h)"
                            : "the bag at Fear No Evil's end a cloth before his face, as the game has it (weapon.txt scenebag 0)");
}

bool Asks(const float* eyes) {
    if (Wanted() || !(scenebag::Away(eyes, scenebag::kRest) < scenebag::kHead))
        return false;
    const unsigned long long now = GetTickCount64();
    if (now - g_askedAt.load(std::memory_order_relaxed) < 100)
        return false;
    g_askedAt.store(now, std::memory_order_relaxed);
    return true;
}

void NoteDraw(const float* rows, const float* eyes) {
    const float at[3] = {rows[3], rows[7], rows[11]};
    const double now = Now();
    std::lock_guard lock(g_mutex);
    const double before = g_state.readAt;
    const bool began = scenebag::Note(g_state, at, eyes, now);
    g_placed |= g_state.on && g_state.readAt != before;
    if (!began)
        return;
    g_tally = Tally{};
    g_over.store(true, std::memory_order_relaxed);
    gripicon::g_watching.store(true, std::memory_order_relaxed);  // (this very picture's eyes)
    Log("Scene bag: the bag is over his head, %.0f cm from the middle of his eyes: everything but it is dark till it's pulled off (scenebag 1)", static_cast<double>(scenebag::Away(at, eyes) * 100.0f));
}

void Missed() {
    if (Wanted())
        g_missed.fetch_add(1, std::memory_order_relaxed);
}

void Lay(ID3D11DeviceContext* ctx, int halves) {
    if (!Wanted() || !ctx)
        return;
    // (An eye without its mask, the scene's first picture's perhaps: dark all over while the bag is still.)
    bool still = false;
    {
        std::lock_guard lock(g_mutex);
        still = g_state.on && Now() - g_state.since < scenebag::kStill && g_state.rise < 0.02f;
    }
    if (still) {
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        scenebagdraw::Ready(device);
        if (device)
            device->Release();
    }
    scenebagdraw::Lay(ctx, still, halves);
}

}  // namespace scenebagrun
